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

/*
 * Demonstration of polling based ADC driver for RP2350.  
 * 
 * Build command: USE_NEWLIB=1 LIBS="timer0.o usbcdc.o gpio.o adc.o" make test_adc.uf2
 */

#include "adc.h"
#include <stdio.h>
#include <stdbool.h>
#include "usbcdc.h"
#include "gpio.h"
#include "timer0.h"

int (* _stdin_getchar)( void ) = usbcdc_console_getchar;
int (* _stdout_putchar)( int ) = usbcdc_console_putchar;

void main()
{
    
	const gpio_t adc_pin = GPIO_ANALOG_PIN( 26 );
    __asm__ volatile ("cpsid i");
    usbcdc_init();
    gpio_init();
    gpio_start(&adc_pin);
    adc_init();
    timer0_init();
    __asm__ volatile ("cpsie i");

    while(!usbcdc_is_dtr_active() )
    {
        /* empty polling loop */
    }

    timer0_delay_us(100000);

    printf("Hit any key to get 3 ADC samples...\n\r");

    /*async main loop*/
    while(1)
    {
        uint16_t adc_out;
        uint32_t average=0;
	char unused;
        while(!usbcdc_try_getchar(&unused))
        {
            /* empty polling loop */
        }
        for( unsigned i=0; i<3; i++ )
        {
            adc_start_conversion(ADC_PIN26_CHANNEL);

            while( !adc_get_result(&adc_out))
            {
            }
            if( i == 1 )
            {
                average += 2*adc_out; 
            }
            else
            {
                average += adc_out; 
            }
        }
        printf("Average of 3 ADC samples: 0x%04x\n\r",(uint16_t)(average/4));
    }
}

