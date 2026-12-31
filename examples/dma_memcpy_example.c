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
 * Build Command:
 * LIBS="dma_memcpy.o usbcdc.o timer0.o" make dma_memcpy_example.uf2
 *
 */
#include "usbcdc.h"
#include "system.h"
#include "dma_memcpy.h"
#include "stdalign.h"
#include "timer0.h"

#define MAXBUF 4*25

#define STR8  "If you are reading this then 8b DMA copy succeeded!\n\r"
#define STR16 "If you are reading this then 16b DMA copy succeeded!\n\r"
#define STR32 "If you are reading this then 32b DMA copy succeeded!\n\r"

/*Note these initializers don't fill entire buffer*/
char buf8[MAXBUF] = STR8;
alignas(16) char buf16[MAXBUF] = STR16;
alignas(32) char buf32[MAXBUF] = STR32;

static void puts( const char *p );

int main()
{
    /*alignas not strictly needed her since auto vars are on stack and 32 aligned
     * However, it helps to document that alignment is needed, costs nothing, and
     * guarantees it
     */
    alignas(32) volatile char buf[]=
        "If you are reading this no DMA has been performed\n\r";

    __disable_irq();
    usbcdc_init();
    dma_memcpy_init();
    timer0_init();
    __enable_irq();

    while(!usbcdc_is_dtr_active() )
    {
        /* empty polling loop */
    }
    timer0_delay_us(500);


    char c;
    bool print_buf=false;
    bool print_help=true;

    while(1){ /* asynchronous loop */
        if(usbcdc_try_console_getchar(&c) )
        {
            buf[0]='\0';
            if( c == '1' )
            {
                dma_memcpy8(  (uint8_t  *)buf, (uint8_t  *) buf8,  MAXBUF );
                print_buf=true;
            }
            else if( c == '2' )
            {
                dma_memcpy16( (uint16_t *)buf, (uint16_t *) buf16, MAXBUF/2 );
                print_buf=true;
            }
            else if( c == '3' )
            {
                dma_memcpy32( (uint32_t *)buf, (uint32_t *)  buf32, MAXBUF/4 );
                print_buf=true;
            }
            else
            {
		usbcdc_try_putchar(c);
                print_help=true;
            }
        }
        if( print_help )
        {
            print_help=false;
            puts("\nHit 1, 2, or 3 to test DMA copy to buffer.\n");
        }
        if( print_buf && dma_memcpy_complete() )
        {
            puts("The buffer contains:\n");
            puts((char *)buf);
            puts("\n");
            print_buf=false;
        }
    }
}

static void puts( const char *p )
{
    while(*p)
    {
        usbcdc_try_console_putchar(*p++);
    }
}
