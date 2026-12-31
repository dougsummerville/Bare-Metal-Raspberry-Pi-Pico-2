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

/* Simple test program for systick driver.
 *
 * Build Command:
 * LIBS="systick.o pico2_led.o" make systick_example.uf2
 *
 * Counter based FSM turns on LED every 1000 ms
 * System time is use to turn it off every 1000 ms starting at 500 ms
 * Result is 1Hz flashing LED
 */

#include "systick.h"
#include "pico2_led.h"
#include <stdint.h>
#include "system.h"
#include <stdbool.h>

void main ( void )
{
    __disable_irq();
    systick_init(1000);
    pico2_led_init();
    __enable_irq();

    uint16_t cntr=0;
    uint64_t next_turn_off_time=499999;

    while(true)
    {
        while( !systick_take_tick() ) {
            __wait_for_interrupt();
        }
        
        //counter-based FSM (ms)
        if( cntr==999 )
        {
            pico2_led_off();
            cntr=0;
        }
        else
        {
            cntr++;
        }
        //time difference
        if( systick_get_time_us() >= next_turn_off_time )
        {
            next_turn_off_time += 1000000;
            pico2_led_on();
        }
    }

}
