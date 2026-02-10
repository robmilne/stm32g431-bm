/**
 * @file iofunc.c
 * @brief Reentrant string conversion routines that do not require stdio.h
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

/*******************************************************************************
*  I N C L U D E    F I L E S
*******************************************************************************/
#include "main.h"
/* This file is compiled if both TERMINAL_ENABLE is 1 and STDIO_ENABLE is 0 */
#if ((1 == TERMINAL_ENABLE) && (0 == STDIO_ENABLE))
#include "iofunc.h"


/*******************************************************************************
*  C O N S T    T E X T
*******************************************************************************/
const char digits[16] = {'0', '1', '2', '3', '4', '5', '6', '7',
                         '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'};


/*******************************************************************************
*  P R I V A T E    F U N C T I O N S
*******************************************************************************/
/* Reverse the order of characters in a string */
static inline void iofuncStrRev(char *begin, char *end) {
    char temp;
    while (end > begin) {
        temp = *end;
        *end-- = *begin;
        *begin++ = temp;
    }
} /* END iofuncStrRev() */

#if (1 == PRINT_FLOAT_ENABLE)
/**
 * @brief Convert int32_t binary to signed decimal ASCII
 * @param [out] dst_ptr Pointer to output buffer
 * @param val int32_t number to convert
 * @param num_dec # of decimal places for fractional calc (ftoa)
 * @return Used for placement of decimal and fractional component of ftoa
 *
 * NB: This function can overflow the destination buffer if the last parameter
 *     is too large.  Refactor without last parameter if this becomes a
 *     public function.
 */
static int iofuncSLtoda(char *dst_ptr, int32_t val, int num_dec) {
    char *wstr = dst_ptr;
    bool  neg_sign = false;
    int idx = 0;

    /* Set sign flag */
    if (val < 0) {
        val = -val;
        neg_sign = true;
    }

    /* Decimal conversion. Number is reversed. */
    do {
        *wstr++ = (char)digits[val % 10];
        idx++;
    } while(val /= 10);

    /* If number of digits required is more than index, add 0s */
    while (idx < num_dec) {
        *wstr++ = '0';
        idx++;
    }

    if (neg_sign) {
        *wstr++ = '-';
        idx++;
    }

    *wstr = '\0';
    /* Reverse String */
    iofuncStrRev(dst_ptr, wstr-1);
    return idx;
} /* END iofuncSLtoda() */
#endif

/*******************************************************************************
*  P U B L I C   F U N C T I O N S
*******************************************************************************/
/**
 * @brief Convert decimal ASCII character to binary byte
 * @param [out] dst_ptr Pointer to output buffer (min size = 1)
 * @param ascii_byte ASCII decimal character input
 * @return True if the input character is a valid decimal number
 */
bool iofuncDAtob(uint8_t* dst_ptr, char ascii_byte) {
    if ((ascii_byte >= '0') && (ascii_byte <= '9')) {
        *dst_ptr = ascii_byte - '0';
        return true;
    }
    return false;
} /* END iofuncDAtob() */

/**
 * @brief Convert uint32_t binary to unsigned decimal ASCII
 * @param [out] dst_ptr Pointer to output buffer (min safe size = 11)
 * @param src_val uint32_t number to convert
 * @return None
 *
 * Use IOFUNC_ULTODA_SZ for destination buffer length
 */
void iofuncULtoda(char *dst_ptr, uint32_t src_val) {
    char *wstr = dst_ptr;

    /* Decimal conversion. Number is reversed. */
    do {
        *wstr++ = (char)digits[src_val % 10];
    } while (src_val /= 10);

    *wstr = '\0';
    /* Reverse String */
    iofuncStrRev(dst_ptr, wstr-1);
} /* END iofuncULtoda() */

/**
 * @brief Convert uint32_t binary to hexadecimal ASCII (no leading zeros)
 * @param [out] dst_ptr Pointer to output buffer (min safe size = 9)
 * @param val uint32_t number to convert
 * @return None
 *
 * Use IOFUNC_ULTOHA_SZ for destination buffer length
 */
void iofuncULtoha(char *dst_ptr, uint32_t val) {
    char*  wstr = dst_ptr;
    uint32_t temp = (uint32_t)val;

    /* Hexadecimal conversion. Number is reversed. */
    do {
    	 /* Get last nibble */
        *wstr++ = (char)digits[temp & 0x0000000F];
    } while (temp >>= 4);

    *wstr = '\0';
    /* Reverse String */
    iofuncStrRev(dst_ptr, wstr-1);
} /* END iofuncULtoha() */

#if (1 == PRINT_FLOAT_ENABLE)
/**
 * @brief Convert a floating-point number to a string
 * @param [out] dst_ptr Pointer to output string buffer (min safe size = 20)
 * @param val Floating point number to convert
 * @param num_dec_places Number of characters after the decimal point
 * @return None
 *
 * Use IOFUNC_FLOAT_SZ for destination buffer length
 */
void iofuncFtoa(char* dst_ptr, float val, int num_dec_places)
{
    /* Extract whole part of float */
    int ipart = (int)val;
    /* Convert whole part to a string and get length of string (idx) */
    int idx = iofuncSLtoda(dst_ptr, ipart, 0);

    if (num_dec_places != 0) {
        float fpart;
        uint32_t scale = 1;

        if (num_dec_places > MAX_FLOAT_DECIMAL_PT) {
            /* Limit value of last arg to iofuncSLtoda */
            num_dec_places = MAX_FLOAT_DECIMAL_PT;
        }

        /* Extract fractional part of float */
    	fpart = val - (float)ipart;
        if (fpart < 0) {
            fpart = 0 - fpart;
        }

        /* Append decimal place to end of string. */
        dst_ptr[idx] = '.';

        /* Scale the fractional part to a whole number. */
        for (int i = 0; i < num_dec_places; i++) {
            scale *= 10;
        }
        fpart = fpart * scale;

        /* Append fractional part to end of string. */
        iofuncSLtoda(dst_ptr + idx + 1, (int)fpart, num_dec_places);
    }
} /* END utiFtoa() */
#endif /* #if (1 == PRINT_FLOAT_ENABLE) */

#endif /* #if ((1 == TERMINAL_ENABLE) && (0 == STDIO_ENABLE)) */
