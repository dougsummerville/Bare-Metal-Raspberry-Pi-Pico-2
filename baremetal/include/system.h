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

/*
 *Helper functions for interrupt manipulation.
 *
 * Note that this header intentionally does not include rp2350/m33.h in order
 * to not bring it into code that should not have access.
 */
#ifndef SYSTEM_H
#define SYSTEM_H

#include <stdint.h>
#include <assert.h>
#include <stdnoreturn.h>


#define __disable_irq( void )  __asm__ volatile ("CPSID I")
#define __enable_irq( void )  __asm__ volatile ("CPSIE I")
#define __set_primask(p) __asm__ volatile ("MSR PRIMASK, %0" : : "r"(p) : "memory")
#define __wait_for_interrupt( void ) __asm__ volatile ("wfi")
#define __set_psp(p) __asm__ volatile ("MSR PSP, %0" : : "r"(p) )
#define __set_control(p) __asm__ volatile ("MSR CONTROL, %0" : : "r"(p) )
#define __data_synchronization_barrier() __asm__ volatile ("DSB")
#define __data_memory_barrier() __asm__ volatile ("DMB")
#define __instruction_synchronization_barrier() __asm__ volatile ("ISB")

noreturn void mcu_reset( void );
static uint32_t __get_control( void );
static uint32_t __get_psp( void );
static uint32_t __get_primask( void );
static void __set_irq_priority( uint8_t irq_num, uint8_t priority_4b);


__attribute__((unused)) static uint32_t __get_control( void )
{
    uint32_t retval;
    __asm__ volatile ("MRS %0, CONTROL" : "=r"(retval) );
    return retval;
}

__attribute__((unused)) static uint32_t __get_psp( void )
{
    uint32_t retval;
    __asm__ volatile ("MRS %0, PSP" : "=r"(retval) );
    return retval;
}

__attribute__((unused)) static uint32_t __get_primask( void )
{
    uint32_t retval;
    __asm__ volatile ("MRS %0, PRIMASK" : "=r"(retval) : : "memory");
    return retval;
}

__attribute__((unused)) static void __set_irq_priority( uint8_t irq_num, uint8_t priority_3b)
{
    assert(priority_3b < 16);
    assert(irq_num < 51);
    volatile uint32_t * const priority_array=(volatile uint32_t * )0xe000e400;
    priority_array[irq_num]=(priority_3b<<4);
}

#endif
