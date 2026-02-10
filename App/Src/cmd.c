/**
 * @file cmd.c
 * @brief Command processor via UART terminal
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
#include "cmd.h"
#include "tests.h"
#include "timer.h"


/*******************************************************************************
*  P R I V A T E    D E F I N I T I O N S
*******************************************************************************/
#define CMD_BUF_SZ     64
#define CMD_ARG_BUF_SZ 32

/* ASCII character definitions */
#define STX  0x02 /* start of text */
#define ETX  0x03 /* end of text */
#define EOT  0x04 /* end of transmission */
#define BS   0x08 /* back space */
#define TAB  0x09 /* tab */
#define LF   0x0A /* line feed */
#define CR   0x0D /* carriage return */
#define ESC  0x1B /* escape */
#define SP   0x20 /* space (lowest valid keyboard entry) */
#define DEL  0x7F /* delete (highest valid keyboard entry) */

#define CMD_TASK_RELOAD	(10u)


/*******************************************************************************
*  C O N S T    T E X T
*******************************************************************************/
const char* ok_cmd_str = ": ok\r\n\n";
const char* fail_cmd_str = ": fail\r\n\n";
const char* unknown_cmd_str = " UNKNOWN COMMAND\r\n";
const char* cmd_menu_str = {
    "*************\r\n"
    "* Test Menu *\r\n"
    "*************\r\n"
    "Type ? for menu\r\n\n"
};


/*******************************************************************************
*  P R I V A T E   D A T A   T Y P E S
*******************************************************************************/
/**
 * @brief Test function prototype
 */
typedef bool cmd_func_t(char* cmd_str);

/**
 * @brief Test structure
 */
typedef struct
{
  cmd_func_t* func;	/*!< test function pointer */
  const char* tag;	/*!< string to match user input (max 8 char) */
  const char* args;	/*!< string description of optional arg (max 24 char) */
  const char* desc; /*!< string description of test function (max 48 char) */
} cmd_test_t;


/*******************************************************************************
*  P R I V A T E    D A T A
*******************************************************************************/
static char     cmd_buf[CMD_BUF_SZ] = {0};
static char*    cmd_buf_ptr         = cmd_buf;
static uint16_t cmd_length          = 0;
static bool     cmd_menu_flag       = true;

#if (1 == TIMER_TYPE_TASK)
static bool         delay_task_flag = false;
static timer_handle cmd_task_hndl;
static timer_handle delay_task_hndl;
#endif /* #if (1 == TIMER_TYPE_TASK) */

/*
 * Tests located in tests.c.  Defines that enable tests are in tests.h
 *
 * For terminal column alignment, use 3-5 chars for the tag string and the
 * equivalent of 3 tabs for the args string.
 */
static cmd_test_t cmds[] = {
#if (1 == RESET_TEST)
    {
        /* Reset via HAL_NVIC_SystemReset() */
        .func = (cmd_func_t*)test_reset,
        .tag = "reset",
        .args = "  \t\t\t",
        .desc = "Reset the MCU programmatically"
    },
#endif /* #if (1 == RESET_TEST) */

#if (1 == PRINT_FLOAT_ENABLE)
    {
        /* Test ASCII to floating point conversion */
        .func = (cmd_func_t*)test_float_io,
        .tag = "float",
        .args = " <float>\t\t",
        .desc = "Test floating point input and printing"
    },
#endif

#if (1 == LED_TESTS)
    {
        /* Test LED timer task */
        .func = (cmd_func_t*)test_led_task,
        .tag = "led",
        .args = " <1-10000>\t\t",
        .desc = "Toggle LED with <milliseconds> period"
    },
    {
        /* Test task loading */
        .func = (cmd_func_t*)test_task_loading,
        .tag = "load",
        .args = " <1-100>\t\t",
        .desc = "Run <n> LED tasks with (500+(n-1)*100) millisec period"
    },
#endif /* #if (1 == LED_TESTS) */

#if (1 == RECURSION_ENABLE)
    {
        /* Test cmdProc/taskProc recursion and stack overflow */
        .func = (cmd_func_t*)test_recursion,
        .tag = "recur",
        .args = " \t\t\t",
        .desc = "Test task recursion"
    },
#endif

    /* End of command list */
    {
        .func = (void*)0,
        .tag = "",
        .args = "",
        .desc = ""
    }
};


/*******************************************************************************
*  P R I V A T E    F U N C T I O N S
*******************************************************************************/
#if (1 == TIMER_TYPE_TASK)
static void cmdDelayTask(void* cb_param_ptr)
{
    (void)cb_param_ptr;
     delay_task_flag = false;
} /* END cmdDelayTask() */
#endif

/**
 * @brief Print command line menu to the UART terminal
 */
static void cmdPrintMenu(void)
{
    char menu_str[100];
    cmd_test_t* test_ptr = cmds;

    cmdPrintString((char*)cmd_menu_str);

    while (strlen(test_ptr->tag) != 0)
    {
#if (0 == STDIO_ENABLE)
        /* Enforce max string lengths with strncat */
        strncpy(menu_str, test_ptr->tag, 8);
        strncat(menu_str, test_ptr->args, 24);
        strncat(menu_str, test_ptr->desc, 64);
        strcat(menu_str, "\r\n");
#else
        snprintf(menu_str, sizeof(menu_str), "%s%s%s\r\n",
                 test_ptr->tag, test_ptr->args, test_ptr->desc);
#endif
        cmdPrintString(menu_str);
        test_ptr++;
    }
    cmdPrintString("\r\n\n");
} /* END cmdPrintMenu() */

/**
 * @brief   Get UART input from keyboard and store to cmd_buf
 * @return  true if carriage return and cmd_buf not empty
 */
static bool cmdGetCmd(void)
{
    char c;

    if (uartReadByte((uint8_t*)&c))
    {
        /* UART RX buffer contains data */
        switch (c)
        {
            case CR:
                /* Echo carriage return */
                uartWrite((uint8_t*)&c, 1);
                if (cmd_length > 0)
                {
                    c = LF;
                    uartWrite((uint8_t*)&c, 1);
                    c = CR;
                }
                /* Write terminator to cmd string */
                *cmd_buf_ptr++ = '\0';
                break;

            case BS:
                /* backspace - overwrite last character with space */
                if (cmd_length > 0) {
                    uint8_t space = SP;

                    cmd_buf_ptr--;
                    cmd_length--;
                    uartWrite((uint8_t*)&c, 1);
                    uartWrite(&space, 1);
                    uartWrite((uint8_t*)&c, 1);
                }
                break;

            default:
                /* Prevent buffer overflow & leave space for terminator
                 * on CR keystroke. */
                if (cmd_length < CMD_BUF_SZ - 1) {
                    /* Printable ASCII */
                    if((c >= SP) || (c < DEL)) {
                      *cmd_buf_ptr++ = c;
                      cmd_length++;
                      /* Echo character to terminal */
                      uartWrite((uint8_t*)&c, 1);
                    }
                }
                break;
        }

        if ((c == CR) && (cmd_length > 0))
        {
            /* Carriage return signifies end of user input.
             * Reset command buffer controls */
            cmd_buf_ptr = cmd_buf;
            cmd_length = 0;
            return true;
        }
    }
    return false;
} /* END cmdGetCmd() */


#if (1 == TIMER_TYPE_TASK)
/**
 * @brief Command Processor Task executed by taskProc()
 * @param cb_param_ptr Unused
 */
static void cmdProc(void* cb_param_ptr)
{
    (void)cb_param_ptr;
#else
/**
 * @brief Command Processor executed in a timer loop
 */
void cmdProc(void)
{
#endif /* #if (1 == TIMER_TYPE_TASK)*/

    if (cmd_menu_flag)
    { /* Display menu */
        cmdPrintMenu();
        cmd_menu_flag = false;
    }

    if (cmdGetCmd())
    { /* User input available in cmd_buf */
        if (cmd_buf[0] == '?')
        { /* Display menu request */
            cmd_menu_flag = true;
        }
        else
        { /* Use strtok to extract tag and a test function argument. */
            bool retval = false;
            bool valid_cmd_flag = false;
            cmd_test_t* test_ptr = cmds;
            char resp_str[32];
            char *token;

            /* Get first string token from cmd_buf */
            token = (void*)0;
            token = strtok(cmd_buf, " ");

            if (token != NULL)
            {
                /* Compare the first token to the test_ptr tag */
                while (strlen(test_ptr->tag) != 0)
                {
                    if (strncmp(test_ptr->tag, token,
                                strlen(test_ptr->tag)) == 0)
                    {
                        char cmd_arg_buf[CMD_ARG_BUF_SZ];

                        /* First token matches with tag of cmd_test_t */
                        valid_cmd_flag = true;

                        /* Get second string token (test function argument) */
                        memset(cmd_arg_buf, 0, CMD_ARG_BUF_SZ);
                        token = strtok(NULL, " ");
                        if ((token != NULL) && (strlen(token) < CMD_ARG_BUF_SZ))
                        {
                            memcpy(cmd_arg_buf, token, strlen(token));
                        }

                        /* Execute the test function.  Note if the second token
                         * is a decimal number string, the function can call
                         * cmdCnvStringToUint16() to convert the string to
                         * an unsigned short. */
                        retval = test_ptr->func(cmd_arg_buf);

                        /* Print boolean test result */
#if (0 == STDIO_ENABLE)
                        strncpy(resp_str, test_ptr->tag,
                                (sizeof(resp_str) - (strlen(fail_cmd_str))));
                        strcat(resp_str, retval ? ok_cmd_str : fail_cmd_str);
#else
                        snprintf(resp_str, sizeof(resp_str), "%s%s",
                                 test_ptr->tag, (retval ? ok_cmd_str : fail_cmd_str));
#endif
                        cmdPrintString(resp_str);
                        /* Exit tag comparison loop */
                        break;
                    }
                    /* Increment test_ptr for next tag compare */
                    test_ptr++;
                }
                if (!valid_cmd_flag)
                {
                    /* No tag match found */
                    cmdPrintString((char*)unknown_cmd_str);
                }
            }
        }
    }
} /* END cmdProc() */


/*******************************************************************************
*  P U B L I C    F U N C T I O N S
*******************************************************************************/
#if (1 == TIMER_TYPE_TASK)
/**
 * @brief Create CmdTask() and cmdDelayTask() timer tasks
 */
void cmdTaskInit(void)
{
    /* Create UART command processor */
    cmd_task_hndl = timerCreateTask(CMD_TASK_RELOAD, cmdProc, ((void*)0),
                           TIMER_CREATE_CYCLIC, TIMER_CREATE_START_NOW);
    /* Validate handle */
    CMD_ASSERT(TIMER_INVALID_HANDLE != cmd_task_hndl);

    /* Create one-shot delay timer - save handle for subsequent use of task */
    delay_task_hndl = timerCreateTask(25, cmdDelayTask, ((void*)0),
                                     TIMER_CREATE_ONESHOT,
                                     TIMER_CREATE_WAIT_START);
    /* Validate handle */
    CMD_ASSERT(TIMER_INVALID_HANDLE != delay_task_hndl);
} /* END cmdTaskInit() */

void cmdStart(void)
{
    timerStartTask(cmd_task_hndl, false);
}
void cmdStop(void)
{
    timerStopTask(cmd_task_hndl);
}

/**
 * @brief Delay timer
 * @param delay Millisecond wait time
 */
void cmdDelay(uint32_t delay)
{
     delay_task_flag = true;
    /* Set the period of the one-shot delay timer task */
    if (timerSetPeriod(delay_task_hndl, delay))
    { /* Valid task and period - start the task */
        timerStartTask(delay_task_hndl, true);
        /* Delete cmdTask to disable terminal */
        timerDeleteTask(cmd_task_hndl);
        while (delay_task_flag)
        {
            taskProc();
        }
    }
} /* END cmdDelay() */
#endif /* #if (1 == TIMER_TYPE_TASK) */

/**
 * @brief Write string to the UART tx queue
 * @param str  Zero terminated character array.
 * @return true if non-zero length string transmitted
 */
bool cmdPrintString(char* str)
{
    int send_len = strlen(str);

    if (send_len > 0)
    {
        int write_len;
        uint8_t* str_ptr = (uint8_t*)str;

        do
        {
            /* Return number of bytes actually written to TX buffer */
            write_len = uartWrite(str_ptr, send_len);
            /* Adjust pointer to and length to unwritten portion of string */
            str_ptr += write_len;
            send_len -= write_len;
        } while (send_len > 0);
        return true;
    }
    return false;
} /* END lpuart1WriteString() */

/**
 * @brief Print function used by CMD_ASSERT macro (see cmd.h)
 * @param [in] filename __FILE__ preprocessor macro that indicates file name
 * @param line_num __LINE__ preprocessor macro that indicates line number
 */
void cmdPrintAssert(uint8_t* filename, int line_num)
{
    char err_str[256] = "Assert: ";
#if (0 == STDIO_ENABLE)
    char ch_buf[IOFUNC_ULTODA_SZ];

    /* strncat max length is (buffer length - (string literals + ch_buf)) */
    strncat(err_str, (char*)filename,
            (sizeof(err_str) - (IOFUNC_ULTODA_SZ + 20)));
    strcat(err_str, " at line: ");
    iofuncULtoda(ch_buf, line_num);
    strcat(err_str, ch_buf);
    strcat(err_str, "\r\n");
#else
    snprintf(err_str, sizeof(err_str), "CMD Assert: %s at line %d\r\n",
             (char*)filename, line_num);
#endif
    cmdPrintString(err_str);

    /* Allow time to send msg before Error_Handler disables UART interrupts */
#if (1 == TIMER_TYPE_TASK)
    cmdDelay(25);
#else
    timerDelay(25);
#endif

    Error_Handler();
} /* END cmdPrintAssert() */

/**
 * @brief Helper function to convert decimal string to a uint16_t binary value
 * @param [in] src_ptr Pointer to buffer containing the input string
 * @param [out] dst_ptr Pointer to uint16_t variable
 * @return true if non-zero length decimal ASCII string converts to uint16_t
 */
bool cmdCnvStringToUint16(char* src_ptr, uint16_t* dst_ptr)
{
#if (1 == STDIO_ENABLE)
    int n;

    /* Reading an integer input */
    sscanf(src_ptr, "%d", &n);
    if (n > 0x0000ffff)
    {
        /* n is too large to fit into 16-bit var */
        return false;
    }
    else
    {
        *dst_ptr = (uint16_t)n;
        return true;
    }
#else
    char* ch_ptr = src_ptr;
    uint8_t temp_buf[5]; /* uint16_t number has max 5 decimal digits */
    uint8_t* buf_ptr = temp_buf;
    int i = 0;

    /* Copy string to temp_buf */
    while (*ch_ptr != '\0')
    {
        /* Prevent temp_buf overflow */
        if (++i > sizeof(temp_buf))
        {
            return false;
        }
        /* Only decimal ASCII input expected */
        if (iofuncDAtob(buf_ptr++, *ch_ptr++) == false)
        {
            return false;
        }
    }

    if (i > 0)
    {
        uint32_t u32_tmp = 0;
        uint32_t factor = 1;

        while (i > 0)
        {
            /* Convert temp_buf array to a binary value */
            i -= 1;
            u32_tmp += (uint32_t)temp_buf[i] * factor;
            factor *= 10;
        }
        if (u32_tmp > 0x0000ffff)
        {
            /* u32_tmp is too large to fit into 16-bit var */
            return false;
        }
        else
        {
            *dst_ptr = (uint16_t)u32_tmp;
            return true;
        }
    }
    /* Empty string */
    return false;
#endif /* #if (1 == STDIO_ENABLE)  */
} /* END cmdCnvStringToUint16() */

#endif /* #if (1 == TERMINAL_ENABLE) */
