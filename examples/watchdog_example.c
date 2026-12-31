/*
 * Copyright (c) 2025-2026 Douglas H. Summerville, Binghamton University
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

/* Simple example program for Watchdog timer driver 
 *
 * Build Command:
 * LIBS="systick.o watchdog.o pico2_led.o" make watchdog_example.uf2
 *
 * Note that we don't normally force a watchdog reset, but this example
 * is to verify that WD works */

#include "watchdog.h"
#include "systick.h"
#include "pico2_led.h"
#include "system.h"
#include <stdint.h>

void task_blocking_led_flash( void );

int main ( void )
{
    __disable_irq();
    systick_init(1000);
    pico2_led_init();
    watchdog_init(1010);
    __enable_irq();

    watchdog_enable();
    pico2_led_on();

    while(1)
    {
        while( !systick_take_tick() )
        {
            __wait_for_interrupt();
        }

        task_blocking_led_flash();

        watchdog_feed();
    }
    return(0);
}

void task_blocking_led_flash( void )
{
    static uint32_t cnt;
    cnt++;
    switch(cnt)
    {
        case 500:
        case 1000:
        case 1500:
        case 2000:
        case 2500:
        case 3000:
            pico2_led_toggle();
            break;
        case 5000:
            while(1); /*force WDR*/
            break;
        default:
            break;
    }
}
