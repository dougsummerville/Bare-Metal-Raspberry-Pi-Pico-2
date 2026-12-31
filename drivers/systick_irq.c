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

#include "systick.h"
#include <stdbool.h>
#include <stdint.h>
#include <rp2350/m33.h>
#include <rp2350/ticks.h>
#include <assert.h>
#include "system.h"

/******* Start of Configurable Stuff***********/
#ifndef MAX_SYSTICK_CALLBACKS
#define MAX_SYSTICK_CALLBACKS 3
#endif

static_assert( MAX_SYSTICK_CALLBACKS < 256, 
		"MAX_SYSTICK_CALLBACKS must be less than 256");

#ifndef SYSTICK_IRQ_PRIORITY
#define SYSTICK_IRQ_PRIORITY (15)
#endif

static_assert(SYSTICK_IRQ_PRIORITY >= 0 && SYSTICK_IRQ_PRIORITY <= 15, 
		"SYSTICK_IRQ_PRIORITY must be between 0 and 15");

/******* End of Configurable Stuff***********/

static uint8_t num_systick_callbacks;
static void (*callback[MAX_SYSTICK_CALLBACKS])( void );
static uint64_t system_ticks;

void configure_systick(uint32_t systick_period_us)
{
	TICKS_PROC0_CTRL_SET = TICKS_PROC0_CTRL_ENABLE_MASK;
	TICKS_PROC0_CYCLES = 1;
	M33_SYST_RVR= systick_period_us;
	M33_SYST_CVR=0;
	M33_SHPR3 = (M33_SHPR3 & ~M33_SHPR3_PRI_15_3_MASK ) 
		    |M33_SHPR3_PRI_15_3(SYSTICK_IRQ_PRIORITY);
	M33_SYST_CSR =    M33_SYST_CSR_CLKSOURCE(0) 
			| M33_SYST_CSR_ENABLE_MASK 
			| M33_SYST_CSR_TICKINT(1);
}

uint64_t get_system_time_in_ticks( void ){
	uint32_t last_primask;
	uint64_t retval;
	last_primask=__get_primask();
	__disable_irq( );
	retval=system_ticks;
	__set_primask(last_primask);
	return retval;
}

bool register_systick_callback( void (*cb)( void ))
{
	bool retval = false;
	if( num_systick_callbacks < MAX_SYSTICK_CALLBACKS)
	{
		callback[num_systick_callbacks++] = cb;
		retval = true;
	}
	return retval;
}

bool systick_has_fired( void )
{
	return M33_SYST_CSR & M33_SYST_CSR_COUNTFLAG_MASK;
}

void SYSTICK_Handler( void )
{
	system_ticks++;
	for( uint8_t i=0; i<num_systick_callbacks; i++)
	{
		callback[i]( );
	}
}
