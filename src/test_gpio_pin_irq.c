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

/* Simple test program for Pico2 GPIO pin driver interrupts. Outputs value of
 * GPIO 1 to Pico2 on-board LED.
 *
 * Build Command: LIBS="gpiopin.o" make test_gpio_irq.uf2
 */

#include "gpiopin.h"
#include <stdbool.h>
#include "systick.h"
#include "interrupt.h"

static volatile bool sw1_flag=false;

void sw1_callback( void );

static const gpio_pin_t swpin = GPIO_INPUT_PIN( 1, GPIO_PIN_PULL_UP, GPIO_PIN_SCHMITT_DISABLE );

void main()
{
	const gpio_pin_t ledpin = GPIO_OUTPUT_PIN( 25, 1, GPIO_PIN_DRIVE_STRENGTH_2MA, GPIO_PIN_SLEW_LOW );

	__disable_irq();
	gpio_subsystem_init();
	gpio_pin_start( &ledpin );
	gpio_pin_start( &swpin );
	gpio_pin_register_irq_callback( &swpin, GPIO_PIN_IRQ_EDGE_HIGH | GPIO_PIN_IRQ_EDGE_LOW, sw1_callback);
	__enable_irq();

	while(1)
	{
		gpio_pin_write(&ledpin, sw1_flag);
	}

}

void sw1_callback( void )
{
	gpio_pin_irq_flags_t flags = gpio_pin_get_irq_status( &swpin );
	if( flags & GPIO_PIN_IRQ_EDGE_HIGH)
		sw1_flag=true;
	else if( flags & GPIO_PIN_IRQ_EDGE_LOW)
		sw1_flag=false;
}
