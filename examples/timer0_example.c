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

/* Simple test program for timer0 driver.
 *
 * Pico2 LED should flash 5x at 1 Hz then flash forever at 2 Hz
 *
 * Build Command:
 * LIBS="timer0.o pico2_led.o" make timer0_example.uf2
 */

#include "pico2_led.h"
#include "timer0.h"
#include "system.h"
#include <stdint.h>

static void callback( void );

void main ( void )
{
	__disable_irq();
	pico2_led_init();
	timer0_init();
	__enable_irq();

	pico2_led_on();

	for( unsigned i=0; i<10; i++ )
	{
		timer0_delay_us( 500000);
		pico2_led_toggle();
	}

	timer0_set_alarm(0, 250000, callback, 15); 

	while(1){
		/* empty main loop */
	}
}

static void callback( void )
{
	pico2_led_toggle();
	timer0_set_alarm(0, 250000, callback, 15); 
}
