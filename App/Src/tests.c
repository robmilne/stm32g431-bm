/**
 * @file tests.c
 * @brief Test functions called by UART command processor
 *
 * Configuration macros in main.h determine the functionality of this file.
 ******************************************************************************
 * @attention
 *
 * The MIT License (MIT)
 *
 * Copyright (c) 2026 Robert Milne
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 *
 */

/*******************************************************************************
*  I N C L U D E    F I L E S
*******************************************************************************/
#include "main.h"
/* The compiler ignores this file if TERMINAL_ENABLE is 0 */
#if (1 == TERMINAL_ENABLE)
#include <string.h>

#if (1 == PRINT_FLOAT_ENABLE)
#include <stdlib.h> /* Req'd for test_float_io function */
extern float _printf_float;
#endif /* #if (1 == PRINT_FLOAT_ENABLE) */

#include "blink.h"
#include "cmd.h"
#include "timer.h"
#include "tests.h"


/*******************************************************************************
*  C O N S T    T E X T
*******************************************************************************/
#if (1 == LED_TESTS)
const char* kbd_prompt_str = " Hit key to quit test. ";
const char* invalid_num_str = " Invalid number. ";
const char* invalid_rng_str = " Invalid range. ";
#endif /* #if (1 == LED_TESTS) */

#if (1 == RECURSION_ENABLE)
const char* stack_ptr_prefix_str = " SP:0x";
const char* rec_prompt_str = "  Press ! key to exit recursions.\r\n";
#endif /* #if (1 == RECURSION_ENABLE) */

#if (1 == RESET_TEST)
const char* resetting_str = " resetting...\r\n";
#endif /* #if (1 == RESET_TEST) */


/*******************************************************************************
*  P R I V A T E    D A T A
*******************************************************************************/
#if (1 == RECURSION_ENABLE)
static int test_recursion_cnt = 0;
#endif /* #if (1 == RECURSION_ENABLE) */


/*******************************************************************************
*  P R I V A T E    F U N C T I O N S
*******************************************************************************/
#if ((1 == TIMER_TYPE_TASK) & (1 == LED_TESTS))
/**
 * @brief Example task (LED toggle)
 * @param cb_param_ptr Unused
 */
static void ledTestTask(void* cb_param_ptr)
{
    (void)cb_param_ptr;
    LL_GPIO_TogglePin(GRN_LED_GPIO_Port, GRN_LED_Pin);
}
#endif


/*******************************************************************************
*  P U B L I C    F U N C T I O N S
*******************************************************************************/
#if (1 == RESET_TEST)
/**
 * @brief Reset system with delay
 * @param [in] cmd_str Number of seconds before reset
 * @return false if time parameter > 60 - else no return due to reset
 */
bool test_reset(char* cmd_str)
{
    cmdPrintString((char*)resetting_str);

    /* Min 10 millisecond delay required to send some string data before reset. */
#if (1 == TIMER_TYPE_TASK)
    cmdDelay(10);
#else
    /* Blocking delay */
    timerDelay(10);
#endif /* #if (1 == TIMER_TYPE_TASK) */

    NVIC_SystemReset();
    return true; /* Never gets here - keep compiler happy */
} /* END test_reset() */
#endif /* #if (1 == RESET_TEST) */

#if (1 == PRINT_FLOAT_ENABLE)
/**
 * @brief Test conversion of ASCII float input to binary
 * @param cmd_str ASCII keyboard input
 * @return false if invalid float value supplied by user
 */
bool test_float_io(char* cmd_str)
{
    /* Conversion between integer and float are via union (4 bytes) */
    union {
        uint32_t i;
        float    f;
    } val_u;

#if (0 == STDIO_ENABLE)
    char float_buf[IOFUNC_FLOAT_SZ];
    char str_buf[64] = "float: ";

    /* <stdlib.h> function to get float from keyboard ASCII input. */
    val_u.f = atof(cmd_str);
    if (val_u.f == 0) {
        /* Invalid input */
        return false;
    }

    /* Print float with MAX_FLOAT_DECIMAL_PT decimal places */
    iofuncFtoa(float_buf, val_u.f, MAX_FLOAT_DECIMAL_PT);
    /* Adjust strncat max len limit for char literals */
    strncat(str_buf, float_buf, (sizeof(str_buf) - 9));
    strcat(str_buf, "\r\n");
    cmdPrintString(str_buf);

    /* Print hex and (decimal) integer */
    strcpy(str_buf, "int: ");
    /* Hex ASCII conversion */
    iofuncULtoha(float_buf, val_u.i);
    strcat(str_buf, float_buf);
    /* Decimal ASCII conversion */
    strcat(str_buf, "  (");
    iofuncULtoda(float_buf, val_u.i);
    strcat(str_buf, float_buf);
    strcat(str_buf, ")\r\n");
    cmdPrintString(str_buf);
    return true;
#else
    /*
     * <stdio.h> coverage for float required changing a line in the
     * cmake/gcc-arm-none-eabi.cmake file...
     *
     * #set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --specs=nano.specs")
     * set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --specs=nano.specs -u _printf_float -u _scanf_float")
    */
    char ch_buf[128];

    int res = sscanf(cmd_str, "%f", &(val_u.f));
    if (res > 0)
    {
        snprintf(ch_buf, sizeof(ch_buf), "float: %f\r\nint: %lx (%lu)\r\n",
                 val_u.f, val_u.i, val_u.i);
        cmdPrintString(ch_buf);
        return true;
    }
    /* Invalid input */
    return false;
#endif /* #if (0 == STDIO_ENABLE) */
} /* END test_float_io() */
#endif /*#if (1 == PRINT_FLOAT_ENABLE) */

#if (1 == LED_TESTS)
/**
 * @brief Test timer with terminal input via LED output
 * @param [in] cmd_str ASCII keyboard input
 * @return false if invalid parameter
 */
bool test_led_task(char* cmd_str)
{
    uint16_t val;
    uint8_t kbd_input;

    /* Get LED blink period (1 - 10000)*/
    if (!cmdCnvStringToUint16(cmd_str, &val))
    {
        cmdPrintString((char*)invalid_num_str);
        return false;
    }
    if ((val < 1) || (val > 10000))
    {
        cmdPrintString((char*)invalid_rng_str);
        return false;
    }

    /*  Prompt for key hit to quit test . */
    cmdPrintString((char*)kbd_prompt_str);
#if (1 == TIMER_TYPE_TASK)
    /* Handle is used to verify creation of the task. */
    timer_handle test_hndl;

    /* Create LED blink task */
    test_hndl = timerCreateTask(val, ledTestTask, ((void*)0),
                        TIMER_CREATE_CYCLIC, TIMER_CREATE_START_NOW);
    /* Validate if task is within MAX_TIMER_TASKS (main.h configuration) */
    CMD_ASSERT(TIMER_INVALID_HANDLE != test_hndl);

    /* Stop terminal task so that it cannot be used by taskProc() */
    cmdStop();

    /* main-like loop that executes until keyboard event */
    for (;;)
    {
        if (uartReadByte(&kbd_input))
        {
            /* Key hit - delete test task and exit loop */
            timerDeleteTask(test_hndl);
            break;
        }

        taskProc();
    }
    /* Restart terminal task */
    cmdStart();

#else

    app_timer_t test_timer;

    timerStamp(&test_timer);
    /* Blocking loop  - main super loop not running */
    for (;;)
    {
        /* Keep USER_BUTTON controlled loop running */
        blinkProc();

        timerElapsed(&test_timer);
        if (test_timer.elapsed >= val)
        {
            LL_GPIO_TogglePin(GRN_LED_GPIO_Port, GRN_LED_Pin);
            timerStamp(&test_timer);
        }
        if (uartReadByte(&kbd_input))
        {
            /* Key hit - exit loop */
            break;
        }
    }
#endif /* #if (1 == TIMER_TYPE_TASK) */
    /* Turn off LED */
    LL_GPIO_ResetOutputPin(GRN_LED_GPIO_Port, GRN_LED_Pin);
    return true;
} /* END test_led_task() */

#define TEST_LOAD_MAX_TASK 100
/**
 * @brief Test to run up to 100 ledTestTask tasks (MAX_TIMER_TASKS permitting)
 * @param [in] cmd_str ASCII keyboard input
 * @return false if invalid parameter
 */
bool test_task_loading(char* cmd_str)
{
    uint16_t val;
    uint8_t kbd_input;
    uint32_t period = 500;
#if (1 == TIMER_TYPE_TASK)
    timer_handle hndl_arr[TEST_LOAD_MAX_TASK];
#else /* #if (1 == TIMER_TYPE_TASK) */
    app_timer_t test_timers[TEST_LOAD_MAX_TASK];
    uint32_t timer_period[TEST_LOAD_MAX_TASK];
#endif /* #if (1 == TIMER_TYPE_TASK) */

    /* Get number of tasks to run */
     if (!cmdCnvStringToUint16(cmd_str, &val))
    {
        cmdPrintString((char*)invalid_num_str);
        return false;
    }
    if ((val < 1) || (val > TEST_LOAD_MAX_TASK))
    {
        cmdPrintString((char*)invalid_rng_str);
        return false;
    }
#if (1 == TIMER_TYPE_TASK)
    for (int i = 0; i < val; i++)
    {
        /* Create LED blink tasks with 500 + ((i - 1) * 100) period*/
        hndl_arr[i] = timerCreateTask(period, ledTestTask, ((void*)0),
                            TIMER_CREATE_CYCLIC, TIMER_CREATE_START_NOW);
        /* Validate if task is within MAX_TIMER_TASKS (main.h configuration) */
        CMD_ASSERT(TIMER_INVALID_HANDLE != hndl_arr[i]);
        period += 100;

    }
    /*  Prompt for key hit to quit test. */
    cmdPrintString((char*)kbd_prompt_str);

    /* Stop terminal task so that it cannot be used by taskProc() */
    cmdStop();

    /* main-like loop that executes until keyboard event */
    for (;;)
    {
        if (uartReadByte(&kbd_input))
        {
            for (int i = 0; i < val; i++)
            {   /* Key hit - delete tasks and exit loop */
                timerDeleteTask(hndl_arr[i]);
            }
            LL_GPIO_ResetOutputPin(GRN_LED_GPIO_Port, GRN_LED_Pin);
            break;
        }

        taskProc();
    }
    /* Restart terminal task */
    cmdStart();

#else

    /*  Prompt for key hit to quit test  */
    cmdPrintString((char*)kbd_prompt_str);
    for (int i = 0; i < val; i++)
    {
        /* Create LED blink periods with 500 + ((i - 1) * 100) value */
        timerStamp(&test_timers[i]);
        timer_period[i] = period + (i * 100);
    }
    for (;;)
    {
        /* Keep USER_BUTTON controlled loop running */
        blinkProc();

        for (int i = 0; i < val; i++)
        {
            timerElapsed(&test_timers[i]);
            if (test_timers[i].elapsed >= timer_period[i])
            {
                LL_GPIO_TogglePin(GRN_LED_GPIO_Port, GRN_LED_Pin);
                timerStamp(&test_timers[i]);
            }
        }
        if (uartReadByte(&kbd_input))
        {
            break;
        }
    }
#endif /* #if (1 == TIMER_TYPE_TASK) */
    /* Turn off LED */
    LL_GPIO_ResetOutputPin(GRN_LED_GPIO_Port, GRN_LED_Pin);
    return true;
} /* END bool test_task_loading() */
#endif /* #if (1 == LED_TESTS) */

#if (1 == RECURSION_ENABLE)
/**
 * @brief Test tasks running inside tasks (recursion)
 * @param cmd_str Unused
 *
 * Recursion of this function is facilitated by the uartPeekByte function which
 * does not disturb the UART RX queue.  This feature enables normal UART
 * processing by cmdProc() while providing a way to break out of the loop by
 * inspecting the 'peeked' input. Since cmdProc() is now free to call another
 * menu function from inside the taskProc() loop, this function can run other
 * functions, including itself.  Multiple recursions will cause a hard fault
 * exception when the stack grows large enough to overrun the variable region
 * of RAM.  The linker map file indicates the address of this boundary.
 */
bool test_recursion(char* cmd_str)
{
    (void)cmd_str;
    /* Large RAM allocation to accelerate stack overflow.
     * Testing shows entering the HardFault_Handler on 14th recursion. */
    char ch_buf[2048];
    uint8_t kbd_input;
    uint32_t sp_val;

    /* Print recursion number, main stack pointer value and prompt recursion
     * unwind with '!' kill char */
#if (0 == STDIO_ENABLE)
    char lng_buf[IOFUNC_ULTODA_SZ];

    test_recursion_cnt++;
    sp_val = __get_MSP();
    iofuncULtoda(ch_buf, (uint32_t)test_recursion_cnt);
    /* Print main stack pointer value*/
    strcat(ch_buf, stack_ptr_prefix_str);
    iofuncULtoha(lng_buf, sp_val);
    strcat(ch_buf, lng_buf);
    strcat(ch_buf, rec_prompt_str);

#else
    test_recursion_cnt++;
    sp_val = __get_MSP();
    snprintf(ch_buf, sizeof(ch_buf), "%i%s%lx%s", test_recursion_cnt,
             stack_ptr_prefix_str, sp_val, rec_prompt_str);
#endif /* #if (0 == STDIO_ENABLE) */
    cmdPrintString(ch_buf);

    /* main-like loop that does not disable the terminal */
    for (;;)
    {
        /* Peek into UART RX buffer for kill character.
         * cmdProc() cannot run recursively if UART bytes are removed from the
         * RX ring buffer for inspection. */
        if (uartPeekByte(&kbd_input))
        {
            /* Specific character to kill test */
            if ((char)'!' == kbd_input)
            {
                test_recursion_cnt--;
                break;
            }
        }
#if (1 == TIMER_TYPE_TASK)
        /* Keep all tasks running */
        taskProc();
#else
        /* Keep USER_BUTTON controlled loop running */
        blinkProc();
        /* Run terminal process */
        cmdProc();
#endif
    }

    /* Turn off LED */
    LL_GPIO_ResetOutputPin(GRN_LED_GPIO_Port, GRN_LED_Pin);
    if (test_recursion_cnt == 0)
    {
        /* Remove kill char from UART RX buffer before return to main loop */
        uartReadByte(&kbd_input);
    }
    return true;
} /* END test_recursion() */
#endif /* #if (1 == RECURSION_ENABLE)  */

#endif /* #if (1 == TERMINAL_ENABLE) */
