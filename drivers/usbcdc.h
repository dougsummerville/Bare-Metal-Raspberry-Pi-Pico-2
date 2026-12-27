/*
 * Copyright (c) 2022-2027 Douglas H. Summerville, Binghamton University 
 *
 * Permission is hereby granted, free of charge, to any person obtaining a 
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

/*USB CDC class driver for pico2
 */

#ifndef USB_CDC_H
#define USB_CDC_H
#include <stdbool.h>

void usbcdc_init( void );
bool usbcdc_is_enumerated( void );
bool usbcdc_try_getchar( char *c );
char usbcdc_getchar( void );
int usbcdc_console_getchar( void );
bool usbcdc_try_console_getchar( int* c );
bool usbcdc_try_putchar( char c );
void usbcdc_putchar( char c);
int usbcdc_console_putchar( int c);
bool usbcdc_try_console_putchar( int c );

bool usbcdc_is_dtr_active( void );
bool usbcdc_is_rts_active( void );

#endif
