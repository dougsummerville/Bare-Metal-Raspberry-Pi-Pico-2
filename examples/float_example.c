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

/* Simple test program for Pico2 GPIO pin driver. Outputs value of swithch
 * on GPIO 1 to Pico2 on-board LED.
 *
 * Build Commands (choose with or withour FPU): 
 *
 * USE_FPU=1 USE_NEWLIB=1 LIBS="usbcdc.o systick.o" make float_example.uf2
 * USE_FPU=0 USE_NEWLIB=1 LIBS="usbcdc.o systick.o" make float_example.uf2
 */

#include "system.h"
#include <stdio.h>
#include <stdlib.h>
#include "usbcdc.h"
#include "systick.h"
#include <math.h>

int (* _stdin_getchar)( ) = usbcdc_console_getchar;
int (* _stdout_putchar)( int c) = usbcdc_console_putchar;

#define NUM_ITERATIONS_PER_ESTIMATE 1000000ul

void main()
{

    __disable_irq();
    systick_init( 1);
    usbcdc_init();
    __enable_irq();

    while(1)
    {
        uint64_t start_time=systick_get_time_us();
        float darts_in_circle = 0.0f;
        float x, y, distance_squared, pi_estimate;
        srand(systick_get_time_us());
        for( unsigned i=0; i<NUM_ITERATIONS_PER_ESTIMATE; i++ )
        {
            x = (float)rand() / (float)RAND_MAX;
            y = (float)rand() / (float)RAND_MAX;
            distance_squared = (x * x) + (y * y);
            if (distance_squared <= 1.0f) {
                darts_in_circle += 1.0f;
            }
        }
        pi_estimate = 4.0f * (darts_in_circle / NUM_ITERATIONS_PER_ESTIMATE);
#if USE_FPU == 1
        printf( "It took %lu us using FPU floats to estimate pi as %f in %lu iterations\n\r",
        (long unsigned)(systick_get_time_us()-start_time),
            pi_estimate,
            NUM_ITERATIONS_PER_ESTIMATE
        );
#else
        printf( "It took %lu us using soft floats to estimate pi as %lu.%lu in %lu iterations\n\r",
        (long unsigned)(systick_get_time_us()-start_time),
            (uint32_t)pi_estimate,(uint32_t)((pi_estimate-3.0)*1000000),
            NUM_ITERATIONS_PER_ESTIMATE
        );
#endif
    }
}
