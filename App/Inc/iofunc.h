/**
 * @file iofunc.h
 * @brief Header for reentrant string conversion routines that do not
 *        require stdio.h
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
#ifndef __IOFUNC_H__
#define	__IOFUNC_H__


/*******************************************************************************
*  I N C L U D E    F I L E S
*******************************************************************************/
#include "main.h"


/*******************************************************************************
*  P U B L I C    D E F I N I T I O N S
*******************************************************************************/
/* Minimum safe char buffer sizes for integer to string conversion routines */
#define IOFUNC_SLTODA_SZ (12u)
#define IOFUNC_ULTODA_SZ (11u)
#define IOFUNC_ULTOHA_SZ (9u)
#define IOFUNC_FLOAT_SZ  (20u)

#define MAX_FLOAT_DECIMAL_PT 6


/*******************************************************************************
*  P U B L I C    F U N C T I O N   P R O T O T Y P E S
*******************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

bool iofuncDAtob(uint8_t *dst_ptr, char ascii_byte);
void utiULtoda(char *dst_ptr, uint32_t val);
void iofuncULtoda(char *dst_ptr, uint32_t src_val) ;
void iofuncULtoha(char *dst_ptr, uint32_t val);

#if (1 == PRINT_FLOAT_ENABLE)
void iofuncFtoa(char* dst_ptr, float val, int num_dec_places);
#endif

#ifdef __cplusplus
}
#endif

#endif	/* #ifndef __IOFUNC_H__ */
