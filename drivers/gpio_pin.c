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
 * Generic GPIO Pin Class written in C to demonstrate basic OOP in C
 */

#include "gpio_pin.h"
#include <stdbool.h>
#include <rp2350/resets.h>
#include <rp2350/sio.h>
#include <rp2350/io_bank0.h>
#include <rp2350/pads_bank0.h>
#include <rp2350/m33.h>
#include <stdint.h>
#include <assert.h>
#include "interrupt.h"

/******* Start of Configurable Stuff***********/
#ifndef GPIO_IRQ_PRIORITY
#define GPIO_IRQ_PRIORITY 15
#endif
static_assert(GPIO_IRQ_PRIORITY >= 0 && GPIO_IRQ_PRIORITY <= 15, "GPIO_IRQ_PRIORITY must be 0-15");


#ifndef GPIO_IRQ_NUM_CALLBACKS
#define GPIO_IRQ_NUM_CALLBACKS 1
#endif

static_assert(GPIO_IRQ_NUM_CALLBACKS <= 255, "GPIO_IRQ_NUM_CALLBACKS must be less than 256");

/******* End of Configurable Stuff***********/

#define GPIO_IRQ_RESETS (RESETS_RESET_IO_BANK0_MASK | RESETS_RESET_PADS_BANK0_MASK)

#define GPIO_IRQ_NUM 21

static gpio_callback_t callback[GPIO_IRQ_NUM_CALLBACKS];
static uint8_t num_registered_callbacks;
static uint32_t gpio_irq_events[4];

typedef struct{ uint32_t status, ctrl;} gpio_regs_t;
static gpio_regs_t volatile * const gpio_regs = (gpio_regs_t *)&IO_BANK0_GPIO0_STATUS;
static uint32_t volatile * const pad_config_regs = &PADS_BANK0_GPIO0;

static bool gpio_irq_handler_is_used;
static void io_irq_bank0_handler( void );

void gpio_pin_init( void )
{
        RESETS_RESET_CLR = GPIO_IRQ_RESETS;
        while((RESETS_RESET_DONE & GPIO_IRQ_RESETS ) != GPIO_IRQ_RESETS )
        {
            /* empty polling loop */
        }
}

inline void __attribute__((always_inline)) gpio_pin_start(const gpio_pin_t *self)
{
    uint32_t pad_config_val = 0;

    switch (self->mode)
    {
        case GPIO_PIN_MODE_OUT:
            pad_config_val = 
		PADS_BANK0_GPIO0_DRIVE(self->drive)
               |PADS_BANK0_GPIO0_SLEWFAST(self->slew);
            if (self->init == 0)
            {
                SIO_GPIO_OUT_CLR = (1 << self->pin);
            }
            else
            {
                SIO_GPIO_OUT_SET = (1 << self->pin);
            }
            SIO_GPIO_OE_SET = (1 << self->pin);
            break;
        case GPIO_PIN_MODE_INOUT:
            pad_config_val = 
                PADS_BANK0_GPIO0_IE(1)
               |PADS_BANK0_GPIO0_DRIVE(self->drive)
               |PADS_BANK0_GPIO0_SLEWFAST(self->slew);
            break;
        case GPIO_PIN_MODE_OPEN_DRAIN:
            pad_config_val = 
		PADS_BANK0_GPIO0_DRIVE(self->drive)
               |PADS_BANK0_GPIO0_SLEWFAST(self->slew);
            SIO_GPIO_OUT_CLR = (1 << self->pin);
            break;
        default: /* IN is safe default */
            pad_config_val = 
                PADS_BANK0_GPIO0_OD(1)
               |PADS_BANK0_GPIO0_IE(1)
               |PADS_BANK0_GPIO0_PUE(self->pull == GPIO_PIN_PULL_UP ? 1 : 0)
               |PADS_BANK0_GPIO0_PDE(self->pull == GPIO_PIN_PULL_DOWN ? 1 : 0)
               |PADS_BANK0_GPIO0_SCHMITT(self->schmitt);
            break;
    }
    pad_config_regs[self->pin] = pad_config_val;
    gpio_regs[self->pin].ctrl = IO_BANK0_GPIO0_CTRL_FUNCSEL(5);
}

void gpio_pin_set(const gpio_pin_t *self)
{
    if(self->mode == GPIO_PIN_MODE_OUT || self->mode == GPIO_PIN_MODE_INOUT)
    {
        SIO_GPIO_OUT_SET = (1<<(self->pin));
    }
    else if(self->mode == GPIO_PIN_MODE_OPEN_DRAIN)
    {
        SIO_GPIO_OE_CLR = (1<<(self->pin));
    }
}

void gpio_pin_clear(const gpio_pin_t *self)
{
    if(self->mode == GPIO_PIN_MODE_OUT || self->mode == GPIO_PIN_MODE_INOUT)
    {
        SIO_GPIO_OUT_CLR = (1<<(self->pin));
    }
    else if(self->mode == GPIO_PIN_MODE_OPEN_DRAIN)
    {
        SIO_GPIO_OE_SET = (1<<(self->pin));
    }
}

void gpio_pin_toggle(const gpio_pin_t *self)
{
    if(self->mode == GPIO_PIN_MODE_OUT || self->mode == GPIO_PIN_MODE_INOUT)
    {
        SIO_GPIO_OUT_XOR = (1<<(self->pin));
    }
    else if(self->mode == GPIO_PIN_MODE_OPEN_DRAIN)
    {
        SIO_GPIO_OE_XOR = (1<<(self->pin));
    }
}

void gpio_pin_write( const gpio_pin_t *self, bool value)
{
    value ? gpio_pin_set(self) : gpio_pin_clear(self);
}

bool gpio_pin_read( const gpio_pin_t *self)
{
    if(self->mode == GPIO_PIN_MODE_OUT)
    {
        return gpio_regs[self->pin].status & IO_BANK0_GPIO0_STATUS_OUTTOPAD_MASK;
    }
    if(self->mode == GPIO_PIN_MODE_INOUT)
    {
        return SIO_GPIO_IN & (1<<self->pin);
    }
    else if(self->mode == GPIO_PIN_MODE_OPEN_DRAIN)
    {
        return !(SIO_GPIO_OE & (1<<(self->pin)));
    }
    else 
    {
        return SIO_GPIO_IN & (1<<(self->pin));
    }
}

void gpio_pin_output_enable( const gpio_pin_t * self )
{
    if(self->mode == GPIO_PIN_MODE_INOUT)
    {
        SIO_GPIO_OE_SET = (1<<self->pin);
    }
    else if(self->mode == GPIO_PIN_MODE_OPEN_DRAIN)
    {
        SIO_GPIO_OE_SET = (1<<self->pin);
    }
}
void gpio_pin_output_disable( const gpio_pin_t * self )
{
    if(self->mode == GPIO_PIN_MODE_INOUT)
    {
        SIO_GPIO_OE_CLR = (1<<self->pin);
    }
    else if(self->mode == GPIO_PIN_MODE_OPEN_DRAIN)
    {
        SIO_GPIO_OE_CLR = (1<<self->pin);
    }
}

bool gpio_pin_register_irq_callback( const gpio_pin_t * pin, gpio_pin_irq_flags_t flags, void (* pcallback)( ) )
{
    if( !gpio_irq_handler_is_used)
    {
        gpio_irq_handler_is_used = true;
        __set_irq_priority( GPIO_IRQ_NUM, GPIO_IRQ_PRIORITY );
        M33_NVIC_ISER0 = ( 1<<GPIO_IRQ_NUM ); //TODO: consider move to interrupt.h
    }
        
    bool retval=false;
    if( num_registered_callbacks < GPIO_IRQ_NUM_CALLBACKS )
    {
        callback[num_registered_callbacks] = pcallback;
	num_registered_callbacks++;
	__dsb();
        gpio_pin_enable_irq( pin, flags);
        retval=true;
    }
    return retval;
}

gpio_pin_irq_flags_t gpio_pin_get_irq_status( const gpio_pin_t *self)
{
    uint8_t events = ((uint8_t *)gpio_irq_events)[self->pin/2];
    if( self->pin%2 == 0 )
        events &= 0x0f;
    else
        events >>= 4;
    return events;
}

void gpio_pin_enable_irq( const gpio_pin_t * self, gpio_pin_irq_flags_t flags)
{
    uint8_t reg_num = self -> pin/8;
    uint8_t reg_offset = (self -> pin%8)*4;
    uint32_t flag_mask = flags << ( reg_offset );
    uint32_t volatile * const enable_reg = &IO_BANK0_PROC0_INTE0_SET+reg_num;

    *enable_reg = ( flag_mask );
}

void gpio_pin_disable_irq( const gpio_pin_t * self, gpio_pin_irq_flags_t flags)
{
    uint8_t reg_num = self -> pin/8;
    uint8_t reg_offset = (self -> pin%8)*4;
    uint32_t flag_mask = flags << ( reg_offset );
    uint32_t volatile * const enable_reg = &IO_BANK0_PROC0_INTE0_CLR+reg_num;

    *enable_reg = ( flag_mask );
}

void IO_IRQ_BANK0_Handler( void )
{
    extern void _DEFAULT_Handler( void);
    if( gpio_irq_handler_is_used )
        io_irq_bank0_handler();
    else
        _DEFAULT_Handler();
}

static void io_irq_bank0_handler( void )
{
    M33_NVIC_ICPR0 = (1<<GPIO_IRQ_NUM);

    for( uint8_t i=0; i<4; i++ )
        gpio_irq_events[i] = (&IO_BANK0_PROC0_INTS0)[i];

    for( uint8_t i=0; i < num_registered_callbacks; i++)
        callback[i]( );

    for( uint8_t i=0; i<4; i++ )
        (&(IO_BANK0_INTR0))[i]=gpio_irq_events[i];
}
