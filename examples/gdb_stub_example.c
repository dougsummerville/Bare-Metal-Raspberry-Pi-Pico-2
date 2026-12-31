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

/* Simple test program for Pico2 LED driver.
 *
 * Build Command:
 * LIBS="pico2_led.o gdb_stub.o usbcdc.o" make gdb_stub_example.uf2
 *
 * LED flashed with volatile delay loop so no other drivers are needed
 */

#include "pico2_led.h"
#include "system.h"
#include "gdb_stub.h"
#include "usbcdc.h"

char (*gdb_stub_getchar)( void )=usbcdc_getchar;
void (*gdb_stub_putchar)( char )=usbcdc_putchar;

#define DELAY 0x00000400

void main ( void )
{

	__disable_irq();
	pico2_led_init();
	usbcdc_init();
	gdb_stub_init();
	__enable_irq();

	volatile unsigned i;

	while(!usbcdc_is_enumerated()){
		/*empty polling loop*/
	}
	for( i=0; i<DELAY; i++);

	gdb_breakpoint();

	while(1){
		pico2_led_toggle();
		pico2_led_toggle();
		pico2_led_toggle();
		pico2_led_toggle();
		pico2_led_toggle();
		for( i=0; i<DELAY; i++);
	}
}
