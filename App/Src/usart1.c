/**
 * @file usart1.c
 * @brief Asynchronous UART serial communication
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
#include "uart.h" /* includes main.h */
/* The compiler ignores this file if CMD_UART is not 2 in main.h */
#if (2 == CMD_UART)
#include <usart1.h>
#include "cmd.h"


/*******************************************************************************
*  P R I V A T E    D E F I N I T I O N S
*******************************************************************************/
/* RXNE and RX FIFO Not Empty Interrupt Enable */
#define ENABLE_RX_IT        SET_BIT(USART1->CR1, USART_CR1_RXNEIE)
#define DISABLE_RX_IT       CLEAR_BIT(USART1->CR1, USART_CR1_RXNEIE)

/* TXE and TX FIFO Not Full Interrupt Enable */
#define ENABLE_TX_IT        SET_BIT(USART1->CR1, USART_CR1_TXEIE)
#define DISABLE_TX_IT       CLEAR_BIT(USART1->CR1, USART_CR1_TXEIE)

#define USART1_TX_BUFFER_SZ 32
#define USART1_RX_BUFFER_SZ 32


/*******************************************************************************
*  P R I V A T E    D A T A
*******************************************************************************/
static uint8_t usart1_tx_buf[USART1_TX_BUFFER_SZ];
static uint8_t usart1_rx_buf[USART1_RX_BUFFER_SZ];

static uart_buf_ctl_t usart1_bufs[NUM_UART_BUFS] =
{
    {   .p_buf = usart1_tx_buf,
        .size = USART1_TX_BUFFER_SZ,
        .head = 0,
        .tail = 0,
        .count = 0
    },
    {   .p_buf = usart1_rx_buf,
        .size = USART1_RX_BUFFER_SZ,
        .head = 0,
        .tail = 0,
        .count = 0
    }
};

static uint32_t usart1_err_code = 0;


/*******************************************************************************
*  P U B L I C    F U N C T I O N S
*******************************************************************************/
/**
 * @brief Callback routine for USART1
 *
 * Executes within the USART1_IRQHandler() interrupt service routine and cannot
 * block.  Access to buffer controls is atomic here.
 */
void usart1ISRCallback(void)
{
    uint32_t isrflags   = READ_REG(USART1->ISR);
    uint32_t cr1its     = READ_REG(USART1->CR1);
    uint32_t errorflags = 0x00U;
    uart_buf_ctl_t* buf_ptr;

    /* Check error flags */
    errorflags = (isrflags & (uint32_t)(USART_ISR_PE | USART_ISR_FE | USART_ISR_ORE | USART_ISR_NE));

    if ((0 == errorflags) || (USART_ISR_ORE == errorflags))
    {
        /* Check RX FIFO Not Empty flag and RX interrupt enabled */
        if ((isrflags & USART_ISR_RXNE) && (cr1its & USART_ISR_RXNE))
        {
            buf_ptr = &usart1_bufs[UART_RX_BUF];

            /* If RX buffer space available, add character */
            if (buf_ptr->count < buf_ptr->size) {
                /* DR register read clears the SR.RXNE bit */
                buf_ptr->p_buf[buf_ptr->head] = (uint8_t)(USART1->RDR & (uint8_t)0x00FF);
                /* Adjust the buffer head (wrap if necessary) and count */
                if(++buf_ptr->head == buf_ptr->size) {
                    buf_ptr->head = 0;
                }
                buf_ptr->count++;
            }
        }
        /* Check TX Data Register Empty flag and TX interrupt enabled */
        if ((isrflags & USART_ISR_TXE) && (cr1its & USART_CR1_TXEIE))
        {
            buf_ptr = &usart1_bufs[UART_TX_BUF];

            /* Check if TX buffer is empty */
            if (buf_ptr->count > 0)
            {
                /* DR register write clears the SR.TXE bit */
                USART1->TDR = buf_ptr->p_buf[buf_ptr->tail];
                /* Adjust the buffer tail (wrap if necessary) and count */
                if (++buf_ptr->tail == buf_ptr->size) {
                    buf_ptr->tail = 0;
                }
                buf_ptr->count--;
            }
            else
            {
                /* Empty buffer - disable TXE interrupt */
                DISABLE_TX_IT;
            }
        }
        if (errorflags & USART_ISR_ORE)
        {
            USART1->ICR &= ~USART_ISR_ORE;
        }
    }
    else
    {
        usart1_err_code = errorflags;
    }
} /* END usart1ISRCallback() */

/**
 * @brief Initialize UART
 */
void usart1Init(void)
{
    /* Enable Rx interrupt */
    ENABLE_RX_IT;
} /* END usart1Init */

/**
 * @brief Copy tx data to tx queue
 * @param src_ptr Pointer to data for transmission
 * @param length Number of bytes to transmit
 * @return Number of bytes written to the tx ring buffer
 */
int usart1Write(uint8_t *src_ptr, uint16_t length)
{
    uint16_t space_available;
    uart_buf_ctl_t* buf_ptr = &usart1_bufs[UART_TX_BUF];
    bool tx_isr_active = false;
    int bytes_written = 0;

    /* Disable the tx interrupt to prevent contention for buffer controls */
    DISABLE_TX_IT;
    if (LL_USART_IsActiveFlag_TXE(USART1))
    {
        tx_isr_active = true;
    }

    /* Check if space available on tx queue */
    space_available = buf_ptr->size - buf_ptr->count;

    if (space_available)
    {
        if (space_available >= length)
        {
            bytes_written = length;
        }
        else
        {
            bytes_written = space_available;
        }
        /* Space available in tx queue - copy data to ring buffer */
        for (int i = 0; i < bytes_written; i++)
        {
            buf_ptr->p_buf[buf_ptr->head] = *src_ptr++;
            /* Adjust the buffer head (wrap if necessary) and count */
            if(++buf_ptr->head == buf_ptr->size) {
                buf_ptr->head = 0;
            }
            buf_ptr->count++;
        }

        /* Enable TXE interrupt */
        ENABLE_TX_IT;
    }
    else if (tx_isr_active)
    {
        /* Re-enable TXE interrupt if it was active */
        ENABLE_TX_IT;
    }
    return bytes_written;
} /* END usart1Write() */

/**
 * @brief Write string to the tx queue
 * @param str  Zero terminated character array.
 * @return true if string data transmitted
 */
bool usart1WriteString(char* str)
{
    int send_len = strlen(str);

    if (send_len > 0)
    {
        int write_len;
        uint8_t* str_ptr = (uint8_t*)str;

        do
        {
            /* Return number of bytes actually written to TX buffer */
            write_len = usart1Write(str_ptr, send_len);
            /* Adjust pointer to and length to unwritten portion of string */
            str_ptr += write_len;
            send_len -= write_len;
        } while (send_len > 0);
        return true;
    }
    return false;
} /* END usart1WriteString() */

/**
 * @brief Copy and remove a byte from the tail of the rx ring buffer
 * @param dst_ptr Pointer to copy destination
 * @return true if rx data copied to dst_ptr
 */
bool usart1ReadByte(uint8_t* dst_ptr)
{
    uart_buf_ctl_t* buf_ptr = &usart1_bufs[UART_RX_BUF];

    /* Disable interrupt to prevent contention for ring buffer controls */
    DISABLE_RX_IT;
    if (buf_ptr->count > 0)
    {
        *dst_ptr = buf_ptr->p_buf[buf_ptr->tail];
        /* Adjust the buffer tail (wrap if necessary) and count */
        if (++buf_ptr->tail == buf_ptr->size) {
            buf_ptr->tail = 0;
        }
        buf_ptr->count--;
        ENABLE_RX_IT;
        return true;
    }
    else
    {
        ENABLE_RX_IT;
        return false;
    }
} /* END usart1ReadByte() */

/**
 * @brief Get UART error code
 * @return error code from UART ISR
 */
uint32_t usart1GetErr(void)
{
    return usart1_err_code;
}

/**
 * @brief Clear UART error code
 */
void usart1ClearErr(void)
{
    usart1_err_code = 0;
}

#if (1 == RECURSION_ENABLE)
/**
 * @brief Copy a byte from the tail of the rx ring buffer
 * @param dst_ptr Pointer to copy destination
 * @return true if rx data copied to dst_ptr
 */
bool usart1PeekByte(uint8_t* dst_ptr)
{
     uart_buf_ctl_t* buf_ptr = &usart1_bufs[UART_RX_BUF];

    /* Disable interrupt to prevent contention for ring buffer controls */
    DISABLE_RX_IT;
    if (buf_ptr->count > 0)
    {
        *dst_ptr = buf_ptr->p_buf[buf_ptr->tail];
        ENABLE_RX_IT;
        return true;
    }
    else
    {
        ENABLE_RX_IT;
        return false;
    }
} /* END usart1PeekByte() */
#endif /* #if (1 == RECURSION_ENABLE) */

#endif /* #if (2 == CMD_UART) */

