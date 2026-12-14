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

/*Example program for the USB CDC Driver
 *
 * Build with LIBS="led.o usbcdc.o" make test_usbcdc.uf2
 *
 */

#include "usbcdc.h"
#include "interrupt.h"
#include "pico2_led.h"

int main()
{
    char c;
    const char prompt[]="Program will echo back each typed key\n\r";

    __disable_irq();

    configure_usbcdc();
    configure_pico2_led();

    __enable_irq();

    //can wait for USB to fully enumerate if initial data loss is a concern
    while(!usbcdc_is_enumerated() )
    {
        /* empty polling loop */
    }
    
    //can use dtr to wait for terminal program to open if desired 
    while(!usbcdc_is_dtr_active() )
    {
        /* empty polling loop */
    }

    //Even at this point, terminals are configuring and can flush data.  A 
    //delay helps
    for( volatile uint32_t x=0; x<14400000; x++)
    {
        /* empty polling loop */
    }

    //LED should turn on only when terminal program is open
    //assuming OS does not set DTR
    turn_on_pico2_led();

    for( const char *p=prompt; *p != 0; p++ )
        usbcdc_putchar(*p);

    while(1){

        if( usbcdc_getchar(&c)){
            usbcdc_putchar(c);
        }
    }
}
