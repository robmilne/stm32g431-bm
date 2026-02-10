/**
 * @file lpuart1.h
 * @brief Header for LPUART1 peripheral
 *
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
#ifndef __UART1_H__
#define __UART1_H__


/*******************************************************************************
*  I N C L U D E    F I L E S
*******************************************************************************/
#include "uart.h"


/*******************************************************************************
*  P U B L I C    F U N C T I O N    P R O T O T Y P E S
*******************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

void	 lpuart1ISRCallback(void);
void	 lpuart1Init(void);
int 	 lpuart1Write(uint8_t *pData, uint16_t Size);
bool	 lpuart1WriteString(char* str);
bool	 lpuart1ReadByte(uint8_t *dst_ptr);
uint32_t lpuart1GetErr(void);
void     lpuart1ClearErr(void);
#if (1 == RECURSION_ENABLE)
bool     lpuart1PeekByte(uint8_t* dst_ptr);
#endif

#ifdef __cplusplus
}
#endif

#endif /* #ifndef __UART1_H__ */
