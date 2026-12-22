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

/* Watchdog timer driver implementation for Pico2 
 *
 * Assumes clk_ref is 1 MHz
 */

#include "watchdog.h"
#include <rp2350/watchdog.h>
#include <rp2350/psm.h>
#include <rp2350/ticks.h>
#include "stdint.h"

/******* Start of Configurable Stuff***********/
/******* End of Configurable Stuff***********/

static uint32_t reload_value;

void watchdog_init( uint32_t reload_us)
{
    WATCHDOG_CTRL_CLR = WATCHDOG_CTRL_ENABLE_MASK;
    PSM_WDSEL = 0x01FFFFFF;
    TICKS_WATCHDOG_CYCLES=12;
    TICKS_WATCHDOG_CTRL = TICKS_WATCHDOG_CTRL_ENABLE(1);
    reload_value = reload_us & 0x00FFFFFF;
}

void watchdog_enable( void )
{
    watchdog_feed();
    WATCHDOG_CTRL_SET = WATCHDOG_CTRL_ENABLE(1);
}

void watchdog_feed( void )
{
    WATCHDOG_LOAD = reload_value;
}

