/**
 * @file timer.h
 * @brief Header for timer routines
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
#ifndef __TIMER_H__
#define	__TIMER_H__


/*******************************************************************************
*  I N C L U D E    F I L E S
*******************************************************************************/
#include "main.h"


/*******************************************************************************
*  P U B L I C    D E F I N I T I O N S
*******************************************************************************/
#define TIMER_INVALID_HANDLE        (-1)

/* timerCreateTask() boolean args */
#define TIMER_CREATE_CYCLIC         true
#define TIMER_CREATE_ONESHOT        false
#define TIMER_CREATE_START_NOW      true
#define TIMER_CREATE_WAIT_START     false

/* timerStartTask() boolean arg */
#define TIMER_START_RELOAD          true
#define TIMER_START_NO_RELOAD       false


/*******************************************************************************
*  P U B L I C    D A T A   T Y P E S
*******************************************************************************/
#if (1 == TIMER_TYPE_TASK)
typedef int timer_handle;
typedef void (*timer_callback)(void* cb_param_ptr);

#else /* #if (1 == TIMER_TYPE_TASK) */

/**
 * @brief Timer struct used for manually measuring elapsed time
 */
typedef struct
{
    uint32_t start;
    uint32_t elapsed;
} app_timer_t;
#endif /* #if (1 == TIMER_TYPE_TASK) */


/*******************************************************************************
*  P U B L I C    F U N C T I O N   P R O T O T Y P E S
*******************************************************************************/
#ifdef	__cplusplus
extern "C" {
#endif

void         timerInit(TIM_TypeDef* timer_ptr);
void         timerISRCallback(void);

#if (1 == TIMER_TYPE_TASK)
timer_handle timerCreateTask(uint32_t period, timer_callback cb_ptr,
                             void* param_ptr, bool is_cyclic, bool is_start);
bool         timerStartTask(timer_handle handle, bool force_reload);
bool         timerStopTask(timer_handle handle);
bool         timerSetPeriod(timer_handle handle, uint32_t period);
bool         timerDeleteTask(timer_handle handle);
void         taskProc(void);
#else
void         timerStamp(app_timer_t* timer_ptr);
void         timerElapsed(app_timer_t* timer_ptr);
void         timerDelay(uint32_t milliseconds);
#endif

#ifdef	__cplusplus
}
#endif

#endif	/* __TIMER_H__ */

