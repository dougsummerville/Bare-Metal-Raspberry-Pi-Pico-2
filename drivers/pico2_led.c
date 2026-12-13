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

/* Driver for Pico 2 onboard led
 * Limitations: will not work on Pico2W since LED is not GPIO connected
 */

#include "pico2_led.h"
#include <rp2350/resets.h>
#include <rp2350/sio.h>
#include <rp2350/io_bank0.h>
#include <rp2350/pads_bank0.h>

/******* Start of Configurable Stuff***********/
/******* End of Configurable Stuff***********/

#define PICO2_LED_POS 25 

#define LED_RESETS (RESETS_RESET_IO_BANK0_MASK | RESETS_RESET_PADS_BANK0_MASK)

void configure_pico2_led( void )
{
    RESETS_RESET_CLR = LED_RESETS;

    while((RESETS_RESET_DONE & LED_RESETS ) != LED_RESETS )
        continue;

    uint32_t volatile * const pad_config_regs = &PADS_BANK0_GPIO0;
    pad_config_regs[PICO2_LED_POS] =  
        PADS_BANK0_GPIO0_OD(0) 
      | PADS_BANK0_GPIO0_IE(0) 
      | PADS_BANK0_GPIO0_DRIVE(0) 
      | PADS_BANK0_GPIO0_PUE(0) 
      | PADS_BANK0_GPIO0_PDE(0) 
      | PADS_BANK0_GPIO0_SCHMITT(0) 
      | PADS_BANK0_GPIO0_SLEWFAST(0);

    typedef struct { uint32_t status, ctrl;} gpio_regs_t;
    gpio_regs_t *gpio_regs = (gpio_regs_t *)&IO_BANK0_GPIO0_STATUS;
    gpio_regs[PICO2_LED_POS].ctrl =  
        IO_BANK0_GPIO0_CTRL_IRQOVER(0)
       |IO_BANK0_GPIO0_CTRL_INOVER(0)
       |IO_BANK0_GPIO0_CTRL_OEOVER(0)
       |IO_BANK0_GPIO0_CTRL_OUTOVER(0)
       |IO_BANK0_GPIO0_CTRL_FUNCSEL(5);

    SIO_GPIO_OE_SET = (1<<PICO2_LED_POS);
}

void turn_on_pico2_led( void )
{
    SIO_GPIO_OUT_SET = (1<<PICO2_LED_POS);
}

void turn_off_pico2_led( void )
{
    SIO_GPIO_OUT_CLR = (1<<PICO2_LED_POS);
}

void toggle_pico2_led( void )
{
    SIO_GPIO_OUT_XOR = (1<<PICO2_LED_POS);
}
