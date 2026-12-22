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

/*Driver for Timer0 
 *
 * This code assumes clk_ref is 1MHz
 */

#include "timer0.h"
#include <rp2350/resets.h>
#include <rp2350/timer.h>
#include <rp2350/m33.h>
#include <rp2350/ticks.h>
#include <stdbool.h>
#include <stdint.h>
#include "interrupt.h"

/******* Start of Configurable Stuff***********/
/******* End of Configurable Stuff***********/

#define TIMER0_IRQ_NUM(x) (x)
#define TIMER0_CURRENT_TIME TIMER0_TIMELR
static void(*callback[4])( void );
static void acknowledge_timer_irq_and_disable( uint8_t alarm );
static void reset_timer_irq_and_enable( uint8_t alarm );

#define TIMER0_RESETS (RESETS_RESET_TIMER0_MASK)

void timer0_init( void )
{
    RESETS_RESET_CLR = TIMER0_RESETS;
    while( (RESETS_RESET_DONE & TIMER0_RESETS) != TIMER0_RESETS)
    {
        /*empty polling loop*/
    }
    TICKS_TIMER0_CTRL_SET = TICKS_TIMER0_CTRL_ENABLE_MASK;
    TICKS_TIMER0_CYCLES = 12;
    M33_NVIC_ISER0 = ((1<<0)|(1<<1)|(1<<2)|(1<<3));
}

uint64_t timer0_get_time_us( void )
{
    uint32_t time_low, time_high;
    time_low  = TIMER0_TIMELR;
    time_high = TIMER0_TIMEHR;
    return ((uint64_t)time_high<<32) | time_low;
}

void timer0_delay_us( uint32_t time_us )
{
    uint64_t start_time=timer0_get_time_us();
    while( timer0_get_time_us() < start_time+time_us )
    {
        /* empty polling loop */
    }
}

void timer0_set_alarm( 
    uint8_t alarm_number, 
    uint32_t alarm_duration_us, 
    void (* pcallback_function)( ), 
    uint8_t priority
)
{
    volatile uint32_t * const timer0_alarm_array = &TIMER0_ALARM0;
    if( alarm_number <= 4 ){
        callback[alarm_number] = pcallback_function;
        timer0_alarm_array[alarm_number] = TIMER0_CURRENT_TIME + alarm_duration_us;
    __set_irq_priority( TIMER0_IRQ_NUM(alarm_number), priority );
        reset_timer_irq_and_enable(alarm_number);
    }
}

void TIMER0_IRQ_0_Handler( void )
{
    acknowledge_timer_irq_and_disable(0);
    callback[0]( );
}

void TIMER0_IRQ_1_Handler( void )
{
    acknowledge_timer_irq_and_disable(1);
    callback[1]( );
}

void TIMER0_IRQ_2_Handler( void )
{
    acknowledge_timer_irq_and_disable(2);
    callback[2]( );
}

void TIMER0_IRQ_3_Handler( void )
{
    acknowledge_timer_irq_and_disable(3);
    callback[3]( );
}

static void acknowledge_timer_irq_and_disable(uint8_t alarm)
{
    TIMER0_INTR = (1<<alarm);
    TIMER0_INTE_CLR = (1<<alarm);
}

static void reset_timer_irq_and_enable(uint8_t alarm)
{
    TIMER0_INTR = (1<<alarm);
    TIMER0_INTE_SET = (1<<alarm);
}
