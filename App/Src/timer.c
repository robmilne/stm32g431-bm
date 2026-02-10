
/**
 * @file    timer.c
 * @brief   Routines for timer tasks or local timer structures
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
#include "timer.h"


/*******************************************************************************
*  P R I V A T E    D E F I N I T I O N S
*******************************************************************************/
/* Timer interrupt enable/disable macros */
#define TIMER_ENABLE_INT(x)      ((x)->DIER |= TIM_DIER_UIE)
#define TIMER_DISABLE_INT(x)     ((x)->DIER &= ~TIM_DIER_UIE)


#if (1 == TIMER_TYPE_TASK)
/*******************************************************************************
*  P R I V A T E    D A T A   T Y P E S
*******************************************************************************/
/**
 * @brief Timer task states
 */
typedef enum time_task_state_e
{
    TIMER_STATE_IDLE,   /*!< Task inactive */
    TIMER_STATE_WAIT,   /*!< Task active and waiting */
    TIMER_STATE_READY   /*!< Task active and ready to execute */
} time_task_state_t;

/**
 * @brief Timer task structure
 */
typedef struct TimerTask_s
{
    timer_handle        handle;         /*!< timer handle */
    bool                is_cyclic;      /*!< true = repeat | false = one-shot */
    time_task_state_t   state;          /*!< idle | wait | ready */
    uint32_t            reload_period;  /*!< timer reload value */
    uint32_t            stop_time;      /*!< timer termination match value */
    timer_callback      callback;       /*!< callback function pointer */
    void*               cb_param_ptr;   /*!< callback parameter pointer */
} TimerTask_t;

/**
 * @brief Timer control structure
 */
struct TimerCtl_t
{
    bool            is_init;    /*!< set to true in timerInit() */
    uint16_t        tasks_sz;   /*!< Number of timer tasks available */
    TimerTask_t*    task_ptr;   /*!< Pointer to the timer task array */
};


/*******************************************************************************
*  P R I V A T E    D A T A
*******************************************************************************/
/* Maximum number of timer tasks configured in main.h */
static TimerTask_t timer_tasks[MAX_TIMER_TASKS];
static struct TimerCtl_t timer_ctrl = {
    .is_init = false,
    .tasks_sz = MAX_TIMER_TASKS,
    .task_ptr = timer_tasks,
};
#endif /* #if (1 == TIMER_TYPE_TASK) */

static uint32_t timer_tick = 0;
static TIM_TypeDef* timer_instance;


/*******************************************************************************
*  P U B L I C    F U N C T I O N S
*******************************************************************************/
/**
 * @brief Initialize timer
 * @param timer_ptr Pointer to STM32 TIM instance
 */
void timerInit(TIM_TypeDef* timer_ptr)
{
#if (1 == TIMER_TYPE_TASK)
    struct TimerCtl_t* ctrl_ptr = &timer_ctrl;
    TimerTask_t* task_ptr = timer_ctrl.task_ptr;

    if (false == ctrl_ptr->is_init)
    { /* Set timer instance used by Interrupt enable/disable macros */
        timer_instance = timer_ptr;
        /* Initialize task array */
        for (int i = 0; i < ctrl_ptr->tasks_sz; i++, task_ptr++)
        {
            task_ptr->handle = TIMER_INVALID_HANDLE;
            task_ptr->reload_period = 0;
            task_ptr->stop_time = 0;
            task_ptr->state = TIMER_STATE_IDLE;
            task_ptr->callback = ((void*)0);
            task_ptr->cb_param_ptr = ((void*)0);
        }
        /* Ready to use. */
        ctrl_ptr->is_init = true;
    }
#else
    /* Set timer instance used by Interrupt enable/disable macros */
    timer_instance = timer_ptr;
#endif
} /* END timerInit() */

/**
 * @brief Callback from timer ISR - determine the status of active tasks
 */
void timerISRCallback(void)
{
#if (1 == TIMER_TYPE_TASK)
    /* Called from _T3Interrupt() */
    struct TimerCtl_t* ctrl_ptr = &timer_ctrl;
    TimerTask_t* task_ptr = timer_ctrl.task_ptr;

    timer_tick++;
    /* Cycle through the timer list */
    for (int i = 0u; i < ctrl_ptr->tasks_sz; i++, task_ptr++)
    {
        if (TIMER_INVALID_HANDLE == task_ptr->handle)
            continue;

        if (TIMER_STATE_WAIT == task_ptr->state)
        { /* Task is waiting for timer period to end */
            if (timer_tick >= task_ptr->stop_time)
            {
                /* Timer task is ready to run.
                 * Setting state control to the TIMER_STATE_READY value will
                 * trigger taskProc() to execute the timer task callback
                 * function.
                 * If the task is cyclic, taskProc() will reset the state and
                 * stop_time controls for the next execution.
                 */
                task_ptr->state = TIMER_STATE_READY;
            }
        }
    }
#else
    timer_tick++;
#endif
} /* END timerISRCallback() */

#if (1 == TIMER_TYPE_TASK)
/**
 * @brief Create a timer task if the timer_ctrl array has space available.
 *
 * @param period Number of ticks between task executions
 * @param cb_ptr Callback function
 * @param param_ptr Argument of callback function - NULL if unused
 * @param is_cyclic [TIMER_CREATE_CYCLIC | TIMER_CREATE_ONESHOT] = [1|0]
 * @param is_start [TIMER_CREATE_START_NOW | TIMER_CREATE_WAIT_START ] = [1|0]
 * @return TIMER_INVALID_HANDLE No free tasks in timer_tasks array
 * @return timer_handle Handle reference to timer task
 */
timer_handle timerCreateTask(uint32_t period,
                             timer_callback cb_ptr,
                             void* param_ptr,
                             bool is_cyclic,
                             bool is_start)
{
    struct TimerCtl_t* ctrl_ptr = &timer_ctrl;
    TimerTask_t* task_ptr = timer_ctrl.task_ptr;
    timer_handle handle = TIMER_INVALID_HANDLE;

    /* Skip if timerInit() has not run. */
    if (ctrl_ptr->is_init)
    { /* Scan for free slot in task list */
        for (int i = 0; i < ctrl_ptr->tasks_sz; i++, task_ptr++)
        {
            if ((TIMER_INVALID_HANDLE == task_ptr->handle) &&
                (cb_ptr != ((void*)0)) &&
                (period > 0))
            { /* Free slot in task list found */
                task_ptr->handle = i;
                task_ptr->is_cyclic = is_cyclic;
                task_ptr->callback = cb_ptr;
                task_ptr->cb_param_ptr = param_ptr;
                task_ptr->reload_period = period;
                if (is_start)
                {  /* Activate task in taskProc() */
                    TIMER_DISABLE_INT(timer_instance);
                    task_ptr->state = TIMER_STATE_WAIT;
                    task_ptr->stop_time = timer_tick + period;
                    TIMER_ENABLE_INT(timer_instance);
                }
                else
                { /* Inactive task in taskProc() */
                    task_ptr->state = TIMER_STATE_IDLE;
                }

                handle = task_ptr->handle;
                break;
            }
        }
    }
    /* Adjust MAX_TIMER_TASKS in main.h if TIMER_INVALID_HANDLE returned */
    return (handle);
}/* END timerCreateTask() */

/**
 * @brief   Enable a timer task
 * @param   timer_handle of task
 * @param   true to force restart of timer period even if already running
 * @return  false (timer not in task list || already active but reload not forced)
 */
bool timerStartTask(timer_handle handle, bool force_reload)
{
    struct TimerCtl_t* ctrl_ptr = &timer_ctrl;

    if (handle < ctrl_ptr->tasks_sz)
    {
        TimerTask_t* task_ptr = &ctrl_ptr->task_ptr[handle];

        if (TIMER_INVALID_HANDLE != task_ptr->handle)
        {
            if ((force_reload || (TIMER_STATE_IDLE == task_ptr->state)) &&
                (task_ptr->reload_period > 0))
            { /* Activate task in taskProc() */
                TIMER_DISABLE_INT(timer_instance);
                task_ptr->state = TIMER_STATE_WAIT;
                task_ptr->stop_time = timer_tick + task_ptr->reload_period;
                TIMER_ENABLE_INT(timer_instance);
                return true;
            }
        }
    }
    return false;
} /* END timerStartTask() */

/**
 * @brief   Disable a timer task but keep it in the task list
 * @param   timer_handle of task
 * @return  true if task exists in the task list.
 *
 * NB: This can be called inside the TimerTask_t callback to disable a cyclic
 *     task until it is restarted with timerStartTask().
 */
bool timerStopTask(timer_handle handle)
{
    struct TimerCtl_t* ctrl_ptr = &timer_ctrl;

    if (handle < ctrl_ptr->tasks_sz)
    {
        TimerTask_t* task_ptr = &ctrl_ptr->task_ptr[handle];

        if (TIMER_INVALID_HANDLE != task_ptr->handle)
        { /* Task is inactive in taskProc */
            TIMER_DISABLE_INT(timer_instance);
            task_ptr->state = TIMER_STATE_IDLE;
            TIMER_ENABLE_INT(timer_instance);
            return true;
        }
    }
    return false;
} /* END timerStopTask() */

/**
 * @brief Update the task timer period.
 * @param timer_handle of task
 * @return true if task exists in the task list.
 */
bool timerSetPeriod(timer_handle handle, uint32_t period)
{
    struct TimerCtl_t* ctrl_ptr = &timer_ctrl;

    if ((handle < ctrl_ptr->tasks_sz) && (period > 0))
    {
        TimerTask_t* task_ptr = &ctrl_ptr->task_ptr[handle];

        if (TIMER_INVALID_HANDLE != task_ptr->handle)
        {
            TIMER_DISABLE_INT(timer_instance);
            task_ptr->reload_period = period;
            TIMER_ENABLE_INT(timer_instance);
            return true;
        }
    }
    return false;
} /* END timerSetPeriod() */

/**
 * @brief Delete a timer task
 * @param timer_handle of task
 * @return true if task exists in timer_tasks[].
 */
bool timerDeleteTask(timer_handle handle)
{
    struct TimerCtl_t* ctrl_ptr = &timer_ctrl;

    if (handle < ctrl_ptr->tasks_sz)
    {
        TimerTask_t* task_ptr = &ctrl_ptr->task_ptr[handle];

        if (TIMER_INVALID_HANDLE != task_ptr->handle)
        { /* Reset task handle to TIMER_INVALID_HANDLE */
            TIMER_DISABLE_INT(timer_instance);
            task_ptr->handle = TIMER_INVALID_HANDLE;
            task_ptr->state = TIMER_STATE_IDLE;
            task_ptr->callback = ((void*)0);
            task_ptr->cb_param_ptr = ((void*)0);
            TIMER_ENABLE_INT(timer_instance);
            return true;
        }
    }
    return false;
} /* END timerDeleteTask() */

/**
 * @brief Process to execute timer tasks - call frequently
 * @param timer_ptr Pointer to TIM instance - used by interrupt macros
 *
 * This function is reentrant such that callback functions can call this
 * function (recursion).
 */
void taskProc(void)
{
    struct TimerCtl_t* ctrl_ptr = &timer_ctrl;

    if (ctrl_ptr->is_init)
    {
        TimerTask_t* task_ptr = timer_ctrl.task_ptr;
        time_task_state_t state;

        for (int i = 0; i < ctrl_ptr->tasks_sz; i++, task_ptr++)
        {
            if (TIMER_INVALID_HANDLE == task_ptr->handle)
                continue;

            /* Task state accesses must temporarily disable the timer interrupt
             * since the ISR callback can alter the state */
            TIMER_DISABLE_INT(timer_instance);
            state = task_ptr->state;
            TIMER_ENABLE_INT(timer_instance);

            if (TIMER_STATE_READY == state)
            {
                /* If task_ptr->state is ready, the task time
                 * has elapsed - Execute the callback function. */
                task_ptr->callback(task_ptr->cb_param_ptr);

                TIMER_DISABLE_INT(timer_instance);
                if (task_ptr->is_cyclic)
                {
                    /* Cyclic task - Reschedule the task if the callback did
                     * not disable the task with timerStopTask() */
                    if (TIMER_STATE_IDLE != task_ptr->state)
                    {
                        task_ptr->state = TIMER_STATE_WAIT;
                        task_ptr->stop_time = timer_tick + task_ptr->reload_period;
                    }
                }
                else
                {
                    /* One-shot task - Disable the task */
                    task_ptr->state = TIMER_STATE_IDLE;
                }
                TIMER_ENABLE_INT(timer_instance);
            }
        }
    }
} /* END taskProc() */

#else
/* TIMER_TYPE_TASK = 0 */
/**
 * @brief Initialize a local timer structure
 * @param [out] timer_ptr Pointer to app_timer_t structure
 */
void timerStamp(app_timer_t* timer_ptr)
{
    TIMER_DISABLE_INT(timer_instance);
    timer_ptr->start = timer_tick;
    TIMER_ENABLE_INT(timer_instance);
} /* END timerStamp() */

/**
 * @brief Measure elapsed time for an app_timer_t structure
 * @param [in][out] timer_ptr Pointer to app_timer_t structure
 */
void timerElapsed(app_timer_t* timer_ptr)
{
    uint32_t temp;

    TIMER_DISABLE_INT(timer_instance);
    temp = timer_tick;
    TIMER_ENABLE_INT(timer_instance);

    /* Accurate for single overflow
     * 32-bit 1ms period is a 49.7 day overflow */
    if (temp > timer_ptr->start)
    {
        timer_ptr->elapsed = temp - timer_ptr->start;
    }
    else
    {
        timer_ptr->elapsed = 0 - timer_ptr->start + temp;
    }
} /* END timerElapsed() */

/**
 * @brief Synchronous timer delay (blocking)
 * @param milliseconds Number of milliseconds to remain in a do loop
 */
void timerDelay(uint32_t milliseconds)
{
    app_timer_t timer;

    timerStamp(&timer);
    do
    {
        timerElapsed(&timer);
    } while (timer.elapsed < milliseconds);
} /* END timerDelay() */

#endif /* #if (1 == TIMER_TYPE_TASK) */
