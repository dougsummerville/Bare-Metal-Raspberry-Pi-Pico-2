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

/* Simple test program for Pico2 GPIO pin driver. Outputs value of active-low 
 * switch on GPIO 1 to Pico2 on-board LED.
 *
 * Build Command:
 * LIBS="gpio.o" make gpio_example.uf2
 */

#include "gpio.h"
#include <stdbool.h>

void main()
{
	gpio_init();

	const gpio_t ledpin = GPIO_OUTPUT_PIN( 25, 1, GPIO_DRIVE_STRENGTH_2MA, GPIO_SLEW_LOW );
	const gpio_t swpin = GPIO_INPUT_PIN( 1, GPIO_PULL_UP, GPIO_SCHMITT_DISABLE );

	gpio_start( &ledpin );
	gpio_start( &swpin );

	while(1)
	{
		gpio_write(&ledpin, gpio_read(&swpin));
	}

}
