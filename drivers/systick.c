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

/* Basic interrupt based systick driver for Pico 2.
 *
 * Assumes a 12MHz clf_ref and configures systick for us resolution
 *
 * Limitation systick time is limited to 24b so reload must be 2^24-1 or less
 *    no assertion checks this since there is no clean way to do it at compile
 *    time in C11.
 */

#include "systick.h"
#include <stdbool.h>
#include <stdint.h>
#include <rp2350/m33.h>
#include <rp2350/ticks.h>
#include <assert.h>
#include "interrupt.h"

/******* Start of Configurable Stuff***********/
#ifndef SYSTICK_IRQ_PRIORITY
#define SYSTICK_IRQ_PRIORITY (15)
#endif

static_assert(SYSTICK_IRQ_PRIORITY >= 0 && SYSTICK_IRQ_PRIORITY <= 15, 
        "SYSTICK_IRQ_PRIORITY must be between 0 and 15");

/******* End of Configurable Stuff***********/

static uint32_t us_per_tick;
static uint64_t time_us;

void systick_init(const uint32_t systick_period_us)
{
    TICKS_PROC0_CTRL_SET = TICKS_PROC0_CTRL_ENABLE_MASK;
    TICKS_PROC0_CYCLES = 12;
    us_per_tick= systick_period_us;
    M33_SYST_RVR= systick_period_us;
    M33_SYST_CVR=0;
    M33_SHPR3 = (M33_SHPR3 & ~M33_SHPR3_PRI_15_3_MASK ) 
            |M33_SHPR3_PRI_15_3(SYSTICK_IRQ_PRIORITY);
    M33_SYST_CSR =    M33_SYST_CSR_CLKSOURCE(0) 
            | M33_SYST_CSR_ENABLE_MASK 
            | M33_SYST_CSR_TICKINT(1);
}

void systick_delay_ticks( uint32_t ticks )
{
    while( ticks )
    {
        while( !systick_take_tick() )
        {
            /* empty polling loop */
        }
        ticks--;
    }
}
uint64_t systick_get_time_us( void ){
    uint32_t last_primask;
    uint64_t retval;
    last_primask=__get_primask();
    __disable_irq( );
    retval=time_us;
    __set_primask(last_primask);
    return retval;
}

bool systick_take_tick( void )
{
    return M33_SYST_CSR & M33_SYST_CSR_COUNTFLAG_MASK;
}

void SYSTICK_Handler( void )
{
    time_us += us_per_tick;
}
