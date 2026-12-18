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
 * USE_FPU=1 USE_NEWLIB=1 LIBS="usbcdc.o systick.o" make test_float.uf2
 * USE_FPU=0 USE_NEWLIB=1 LIBS="usbcdc.o systick.o" make test_float.uf2
 */

#include <stdio.h>
#include <stdlib.h>
#include "usbcdc.h"
#include "systick.h"
#include <math.h>

int (* _stdin_getchar)( char *c) = usbcdc_getchar;
int (* _stdout_putchar)( char c) = usbcdc_putchar;

#define NUM_ITERATIONS_PER_ESTIMATE 1000000ul

void main()
{

    __asm__ volatile ("cpsid i");
    configure_systick( 1);
    configure_usbcdc();
    __asm__ volatile ("cpsie i");

    while(1)
    {
        uint64_t start_time=get_system_time_us();
        float darts_in_circle = 0.0f;
        float x, y, distance_squared, pi_estimate;
        srand(get_system_time_us());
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
        (long unsigned)(get_system_time_us()-start_time),
            pi_estimate,
            NUM_ITERATIONS_PER_ESTIMATE
        );
#else
        printf( "It took %lu us using soft floats to estimate pi as %lu.%lu in %lu iterations\n\r",
        (long unsigned)(get_system_time_us()-start_time),
            (uint32_t)pi_estimate,(uint32_t)((pi_estimate-3.0)*1000000),
            NUM_ITERATIONS_PER_ESTIMATE
        );
#endif
    }
}
