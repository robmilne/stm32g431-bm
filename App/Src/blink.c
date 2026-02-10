/**
 * @file blink.c
 * @brief Control LED blinking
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
#include "cmd.h"
#include "timer.h"


/*******************************************************************************
*  P R I V A T E    D E F I N I T I O N S
*******************************************************************************/
#define BLINK_DEFAULT_PERIOD (500u)


/*******************************************************************************
*  P R I V A T E    D A T A    T Y P E S
*******************************************************************************/
/**
 * @brief Blink states
 */
enum
{
    BLINK_OFF_STATE = 0,
    BLINK_DEFAULT_RATE_STATE,
    BLINK_DOUBLE_RATE_STATE,
    /*************/
    BLINK_MAX_STATE
};


/*******************************************************************************
*  P R I V A T E    D A T A
*******************************************************************************/
static int blink_state = BLINK_OFF_STATE;
static uint32_t blink_period = BLINK_DEFAULT_PERIOD;
#if (1 == TIMER_TYPE_TASK)
static timer_handle led_task_hndl = TIMER_INVALID_HANDLE;

#else

static app_timer_t blink_timer;
static bool blink_running = false;
#endif /* #if (1 == TIMER_TYPE_TASK) */


/*******************************************************************************
*  P R I V A T E    F U N C T I O N S
*******************************************************************************/
#if (1 == TIMER_TYPE_TASK)
/**
 * @brief Simple timer task example (LED toggle)
 * @param cb_param_ptr Unused
 */
static void blinkTask(void* cb_param_ptr)
{
    (void)cb_param_ptr;
    LL_GPIO_TogglePin(GRN_LED_GPIO_Port, GRN_LED_Pin);
}
#endif /* #if (1 == TIMER_TYPE_TASK) */


/*******************************************************************************
*  P U B L I C    F U N C T I O N S
*******************************************************************************/
#if (1 == TIMER_TYPE_TASK)
/**
 * @brief Instantiate LED blink task
 */
void blinkTaskInit(void)
{
    if (TIMER_INVALID_HANDLE == led_task_hndl)
    {
        /* Defer start of blinkTask.
         * Started in blinkBtnCallback */
        led_task_hndl = timerCreateTask(blink_period, blinkTask, ((void*)0),
                                        TIMER_CREATE_CYCLIC,
                                        TIMER_CREATE_WAIT_START);
        /* Validate handle */
        CMD_ASSERT(TIMER_INVALID_HANDLE != led_task_hndl);
    }
} /* END blinkTaskInit() */

#else

/**
 * @brief Toggle GRN_LED pin
 *
 * NB: Must be called frequently for accuracy
 */
void blinkProc(void)
{
    if (blink_running)
    {
        timerElapsed(&blink_timer);
        if (blink_timer.elapsed >= blink_period)
        {
            LL_GPIO_TogglePin(GRN_LED_GPIO_Port, GRN_LED_Pin);
            timerStamp(&blink_timer);
        }
    }
} /* END blinkProc() */
#endif /* #if (0 == TIMER_TYPE_TASK) */

/**
 * @brief Callback function from button interrupt to control LED blink
 */
void blinkBtnCallback(void)
{
#if (1 == TIMER_TYPE_TASK)
    /* Skip if blinkTaskInit() has not run. */
    if (TIMER_INVALID_HANDLE != led_task_hndl)
    {
        /* Increment the state on a button event.  */
        blink_state++;

        /* State machine that sets the blink_period according to state. */
        switch (blink_state)
        {
        case BLINK_DEFAULT_RATE_STATE:
            if (timerSetPeriod(led_task_hndl, BLINK_DEFAULT_PERIOD))
            {
                /* force_reload parameter does not need to be true since the
                 * previous task state was idle. */
                timerStartTask(led_task_hndl, false);
            }
            break;

        case BLINK_DOUBLE_RATE_STATE:
            if (timerSetPeriod(led_task_hndl, (BLINK_DEFAULT_PERIOD >> 1)))
            {
                /* true arg forces immediate period change since the previous
                 * task state was not idle */
                timerStartTask(led_task_hndl, true);
            }
            break;

        case BLINK_MAX_STATE:
        default:
            /* Set task state to idle */
            timerStopTask(led_task_hndl);
            /* Reset state and turn off LED */
            blink_state = BLINK_OFF_STATE;
            LL_GPIO_ResetOutputPin(GRN_LED_GPIO_Port, GRN_LED_Pin);
            break;
        }
    }

#else

    /* Increment the state on a button event. */
    blink_state++;

    /* State machine that sets the blink_period according to state. */
    switch (blink_state)
    {
    case BLINK_DEFAULT_RATE_STATE:
        blink_running = true;
        timerStamp(&blink_timer);
        blink_period = BLINK_DEFAULT_PERIOD;
        break;

    case BLINK_DOUBLE_RATE_STATE:
        blink_running = true;
        timerStamp(&blink_timer);
        blink_period = BLINK_DEFAULT_PERIOD >> 1;
        break;

    case BLINK_MAX_STATE:
    default:
        /* Set task state to idle */
        blink_running = false;
        /* Reset state and turn off LED */
        blink_state = BLINK_OFF_STATE;
        LL_GPIO_ResetOutputPin(GRN_LED_GPIO_Port, GRN_LED_Pin);
        break;
    }
#endif /* #if (1 == TIMER_TYPE_TASK) */
} /* END blinkBtnCallback() */

/**
 * @brief Stop the LED blink task
 */
void blinkStop(void)
{
#if (1 == TIMER_TYPE_TASK)
    if (TIMER_INVALID_HANDLE != led_task_hndl)
    {
        /* Set task state to idle */
        timerStopTask(led_task_hndl);
    }
#else
    /* Set task state to idle */
    blink_running = false;
#endif /* #if (1 == TIMER_TYPE_TASK) */

    /* Reset state and turn off LED */
    blink_state = BLINK_OFF_STATE;
    LL_GPIO_ResetOutputPin(GRN_LED_GPIO_Port, GRN_LED_Pin);
} /* END blinkStop() */
