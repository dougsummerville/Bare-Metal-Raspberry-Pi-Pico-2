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

/* Simple test program for Pico2 GPIO pin driver interrupts. Falling edge on
 * GPIO 1 turns on Pico2 LED and falling edge on GPIO2 turns it off.
 *
 * Demonstrates single and shared callbacks
 *
 * Build Command: 
 *     CFLAGS=-DGPIO_IRQ_CALLBACKS=2 LIBS="gpio.o" make clean test_gpio_irq.uf2
 */

#include "gpio.h"
#include <stdbool.h>
#include "interrupt.h"

static volatile bool sw_flag=false;

void sw0_callback( void );
void sw12_callback( void );

static const gpio_t sw_pin0 = 
    GPIO_INPUT_PIN( 0, GPIO_PULL_UP, GPIO_SCHMITT_DISABLE );
static const gpio_t sw_pin1 = 
    GPIO_INPUT_PIN( 1, GPIO_PULL_UP, GPIO_SCHMITT_DISABLE );
static const gpio_t sw_pin2 = 
    GPIO_INPUT_PIN( 2, GPIO_PULL_UP, GPIO_SCHMITT_DISABLE );
const gpio_t led_pin = 
    GPIO_OUTPUT_PIN( 25, 1, GPIO_DRIVE_STRENGTH_2MA, GPIO_SLEW_LOW );

void flash_error_on_pico2_led( void );

void main()
{
    bool configuration_succeeded=true;

    __disable_irq();
    gpio_init();
    gpio_start( &led_pin );
    gpio_start( &sw_pin0 );
    gpio_start( &sw_pin1 );
    gpio_start( &sw_pin2 );
    configuration_succeeded &= gpio_register_irq_callback( &sw_pin0, 
            GPIO_IRQ_EDGE_HIGH, sw0_callback );
    configuration_succeeded &= gpio_register_irq_callback( &sw_pin1, 
            GPIO_IRQ_EDGE_LOW, sw12_callback );
    configuration_succeeded &= gpio_register_irq_callback( &sw_pin2, 
            GPIO_IRQ_EDGE_HIGH | GPIO_IRQ_EDGE_LOW, sw12_callback );
    __enable_irq();

    if( !configuration_succeeded )
    {
        flash_error_on_pico2_led();
    }

    while(1)
    {
        gpio_write(&led_pin, sw_flag);
    }

}

void sw0_callback( void )
{
    gpio_irq_flags_t flags0 = gpio_get_irq_status( &sw_pin0 );
    if( flags0 & GPIO_IRQ_EDGE_HIGH)
    {
        sw_flag=!sw_flag;
    }
}

void sw12_callback( void )
{
    gpio_irq_flags_t flags1 = gpio_get_irq_status( &sw_pin1 );
    gpio_irq_flags_t flags2 = gpio_get_irq_status( &sw_pin2 );
    if( flags1 & GPIO_IRQ_EDGE_LOW)
    {
        sw_flag=false;
    }
    if( flags2 & (GPIO_IRQ_EDGE_LOW|GPIO_IRQ_EDGE_LOW) )
    {
        sw_flag=true;
    }
}

void flash_error_on_pico2_led()
{
    while(1)
    {
        gpio_toggle(&led_pin);
        for( volatile unsigned i=0; i<1000000; i++ )
        {
            /* empty loop */
        }
    }
}
