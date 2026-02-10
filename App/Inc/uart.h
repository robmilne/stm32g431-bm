/**
 * @file uart.h
 * @brief Common header for interrupt based UART drivers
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
#ifndef __UART_H__
#define __UART_H__

/*******************************************************************************
*  I N C L U D E    F I L E S
*******************************************************************************/
#include "main.h"

#if (1 == CMD_UART)
#define TERMINAL_ENABLE 1
/* ST-LINK USB Virtual COM port on Nucleo64 STM32G4 board with default jumpers */
#include "lpuart1.h"
#endif

#if (2 == CMD_UART)
#define TERMINAL_ENABLE 1
/* Arduino TX/RX pins on Nucleo64 STM32G4 board with default jumpers */
#include "usart1.h"
#endif

#if (CMD_UART > 2)
#error Invalid CMD_UART definition in main.h
#endif


/*******************************************************************************
*  P U B L I C    D E F I N I T I O N S
*******************************************************************************/
#if (0 == CMD_UART)
#define uartISRCallback() ((void)0)
#define uartInit() ((void)0)
#define uartWrite() ((void)0)
#define uartReadByte() ((void)0)
#define	uartPeekByte() ((void)0)
#define uartGetErr() ((void)0)
#define uartClearErr() ((void)0)
#endif

#if (1 == CMD_UART)
#define uartISRCallback     lpuart1ISRCallback
#define uartInit            lpuart1Init
#define uartWrite           lpuart1Write
#define uartReadByte        lpuart1ReadByte
#define uartGetErr          lpuart1GetErr
#define uartClearErr        lpuart1ClearErr
#if (1 == RECURSION_ENABLE)
#define	uartPeekByte        lpuart1PeekByte
#else
#define	uartPeekByte()      ((void)0)
#endif
#endif

#if (2 == CMD_UART)
#define uartISRCallback     usart1ISRCallback
#define uartInit            usart1Init
#define uartWrite           usart1Write
#define uartReadByte        usart1ReadByte
#define uartGetErr          usart1GetErr
#define uartClearErr        usart1ClearErr
#if (1 == RECURSION_ENABLE)
#define	uartPeekByte        usart1PeekByte
#else
#define	uartPeekByte()      ((void)0)
#endif
#endif


/*******************************************************************************
*  P U B L I C    D A T A    T Y P E S
*******************************************************************************/
/**
 * @brief Ring buffer control structure
 */
typedef struct
{
	uint8_t*	p_buf;	/*!< Pointer to array */
	uint16_t	size;	/*!< Size of array */
	uint16_t	head;	/*!< Array index of next free location in array */
	uint16_t 	tail;	/*!< Array index of first used location in array */
	uint16_t	count;	/*!< Number of locations used */
} uart_buf_ctl_t;

/**
 * @brief UART buffers
 */
enum
{
  UART_TX_BUF,
  UART_RX_BUF,
  /***********/
  NUM_UART_BUFS
};

#endif /* #ifndef __UART_H__ */
