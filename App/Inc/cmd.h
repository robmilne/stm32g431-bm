/**
 * @file cmd.h
 * @brief Header for UART based test task and unit test helper functions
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
#ifndef __CMD_H__
#define	__CMD_H__

/*******************************************************************************
*  I N C L U D E    F I L E S
*******************************************************************************/
#include <string.h>
#include "main.h"
/* Entire file is ignored if TERMINAL_ENABLE is 0 */
#if (1 == TERMINAL_ENABLE)
#include <uart.h>
#if (1 == STDIO_ENABLE)
#include <stdio.h>
#else
#include "iofunc.h"
#endif


/*******************************************************************************
*  P U B L I C    D E F I N I T I O N S
*******************************************************************************/
#define CMD_ASSERT(expr) ((expr) ? (void)0U : cmdPrintAssert((uint8_t *)__FILE__, __LINE__))

#else

#define CMD_ASSERT(expr)
#endif /* #if (1 == TERMINAL_ENABLE) */


/*******************************************************************************
*  P U B L I C    F U N C T I O N    P R O T O T Y P E S
*******************************************************************************/
#ifdef	__cplusplus
extern "C" {
#endif

#if (0 == TERMINAL_ENABLE)

#define cmdTaskInit() ((void)0)
#define cmdStart() ((void)0)
#define cmdStop() ((void)0)
#define cmdDelay() ((void)0)
#define cmdProc() ((void)0)
#define cmdPrintString() ((void)0)
#define cmdPrintHexBuffer() ((void)0)
#define cmdPrintAssert() ((void)0)
#define cmdCnvStringToUint16() ((void)0)

#else

#if (1 == TIMER_TYPE_TASK)
  void cmdTaskInit(void);
  void cmdStart(void);
  void cmdStop(void);
  void cmdDelay(uint32_t delay);
#else
  #define cmdTaskInit() (void(0))
  #define cmdStart() ((void)0)
  #define cmdStop() ((void)0)
  #define cmdDelay() ((void)0)
  void cmdProc(void);
#endif
bool cmdPrintString(char* str);
void cmdPrintHexBuffer(uint8_t* src_ptr, int len);
void cmdPrintAssert(uint8_t* filename, int line_num);
bool cmdCnvStringToUint16(char* src_ptr, uint16_t* dst_ptr);
#endif

#ifdef	__cplusplus
}
#endif

#endif	/* #ifndef __CMD_H__ */
