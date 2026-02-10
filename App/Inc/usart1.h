/**
 * @file usart1.h
 * @brief Header for USART1 peripheral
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
#ifndef __USART1_H__
#define __USART1_H__


/*******************************************************************************
*  I N C L U D E    F I L E S
*******************************************************************************/
#include "uart.h"


/*******************************************************************************
*  P U B L I C    F U N C T I O N    P R O T O T Y P E S
*******************************************************************************/
#ifdef	__cplusplus
extern "C" {
#endif

void	 usart1ISRCallback(void);
void	 usart1Init(void);
int 	 usart1Write(uint8_t *pData, uint16_t Size);
bool	 usart1WriteString(char* str);
bool	 usart1ReadByte(uint8_t *dst_ptr);
uint32_t usart1GetErr(void);
void     usart1ClearErr(void);
#if (1 == RECURSION_ENABLE)
bool     usart1PeekByte(uint8_t* dst_ptr);
#endif

#ifdef	__cplusplus
}
#endif

#endif /* #ifndef __USART1_H__ */
