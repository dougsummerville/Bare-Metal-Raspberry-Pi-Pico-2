/*
 * Copyright (c) 2025-2027 Douglas H. Summerville, Binghamton University
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

/* Example program to test DMA memcpy 
 *
 * Build Command: LIBS="dma.o usbcdc.o" make test_dma_memcpy.uf2 
 *
 */
#include "usbcdc.h"
#include "interrupt.h"
#include "dma_memcpy.h"

const char *msg8="If you are reading this then 8b DMA memcpy works!\n\r";

const uint16_t *msg16 = (uint16_t []){
    'I' | 'f' << 8,
    ' ' | 'y' << 8,
    'o' | 'u' << 8,
    ' ' | 'a' << 8,
    'r' | 'e' << 8,
    ' ' | 'r' << 8,
    'e' | 'a' << 8,
    'd' | 'i' << 8,
    'n' | 'g' << 8,
    ' ' | 't' << 8,
    'h' | 'i' << 8,
    's' | ' ' << 8,
    't' | 'h' << 8,
    'e' | 'n' << 8,
    ' ' | '1' << 8,
    '6' | 'b' << 8,
    ' ' | 'D' << 8,
    'M' | 'A' << 8,
    ' ' | 'w' << 8,
    'o' | 'r' << 8,
    'k' | 's' << 8,
    '!' | '\n' << 8,
    '\r' | 0 << 8
};

const uint32_t *msg32 = (uint32_t []){
    'I' | 'f' << 8 | ' ' << 16 | 'y' << 24,
    'o' | 'u' << 8 | ' ' << 16 | 'a' << 24,
    'r' | 'e' << 8 | ' ' << 16 | 'r' << 24,
    'e' | 'a' << 8 | 'd' << 16 | 'i' << 24,
    'n' | 'g' << 8 | ' ' << 16 | 't' << 24,
    'h' | 'i' << 8 | 's' << 16 | ' ' << 24,
    't' | 'h' << 8 | 'e' << 16 | 'n' << 24,
    ' ' | '3' << 8 | '2' << 16 | 'b' << 24,
    ' ' | 'D' << 8 | 'M' << 16 | 'A' << 24,
    ' ' | 'w' << 8 | 'o' << 16 | 'r' << 24,
    'k' | 's' << 8 | '!' << 16 | '\n' << 24,
    '\r' | 0 << 8
};

static void puts( char *p );

int main()
{
    char c;
    //Auto variables are aligned on uint32!
    char buf[100]="If you are reading this no DMA has been performed\n\r";

    __disable_irq();
    usbcdc_init();
    dma_memcpy_init();
    __enable_irq();

    while(!usbcdc_is_dtr_active() )
    {
        /* empty polling loop */
    }


    while(1){
        puts("Hit 1, 2, or 3 to test DMA copy to buffer."
             "  Then hit p to print buffer.\n\r");

        while(!usbcdc_getchar(&c) )
        {
            /* empty polling loop */
        }
        if( c == '1' )
        {
            dma_memcpy8( (uint8_t *)buf, (uint8_t *)msg8, 52 );
            continue;
        }
        else if( c == '2' )
        {
            dma_memcpy16( (uint16_t *)buf, msg16, 52/2 );
            continue;
        }
        else if( c == '3' )
        {
            dma_memcpy32( (uint32_t *)buf, msg32, 52/4 );
            continue;
        }
        else if( c == 'p' )
        {
            while( !dma_memcpy_complete() )
            {
                /* empty polling loop */
            }
            puts(buf);
        }
    }
}

static void puts( char *p )
{
    while(*p)
    {
        usbcdc_putchar(*p++);
    }
}
