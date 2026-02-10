/**
 * @file tests.h
 * @brief Header for test functions called by UART command processor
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
#ifndef __TESTS_H__
#define __TESTS_H__

/*******************************************************************************
*  I N C L U D E    F I L E S
*******************************************************************************/
#include "main.h"


/*******************************************************************************
*  P U B L I C    D E F I N I T I O N S
*******************************************************************************/
/* Configure which test functions appear in the terminal menu */
#define RESET_TEST 1     /* Reset MCU with timer delay */
#define LED_TESTS 1      /* LED blink tests that mimic a main loop */


/*******************************************************************************
*  P U B L I C    F U N C T I O N    P R O T O T Y P E S
*******************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

#if (1 == PRINT_FLOAT_ENABLE)
bool test_float_io(char* cmd_str);
#endif

#if (1 == RESET_TEST)
  bool test_reset(char* cmd_str);
#endif

#if (1 == LED_TESTS)
  bool test_led_task(char* cmd_str);
  bool test_task_loading(char* cmd_str);
#endif

#if (1 == RECURSION_ENABLE) 
  bool test_recursion(char* cmd_str);
#endif

#ifdef __cplusplus
}
#endif

#endif /* #ifndef __TESTS_H__ */
