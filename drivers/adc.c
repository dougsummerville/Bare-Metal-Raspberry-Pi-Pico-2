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
 * Polling based ADC driver for RP2350.  
 * 
 * This code assumes USBPLL is configured for 144 MHz
 */

#include "adc.h"
#include <rp2350/clocks.h>
#include <rp2350/pll.h>
#include <rp2350/resets.h>
#include <rp2350/adc.h>
#include <rp2350/pads_bank0.h>

#include <stdint.h>
#include <stdbool.h>

/******* Start of Configurable Stuff***********/
/******* End of Configurable Stuff***********/

//Analog pin(s) that can be used with this driver
#define USE_ADC_PIN_26
#define USE_ADC_PIN_27
#define USE_ADC_PIN_28
#define USE_ADC_PIN_29

#define ADC_RESETS ( RESETS_RESET_ADC_MASK \
           | RESETS_RESET_IO_BANK0_MASK \
           | RESETS_RESET_PADS_BANK0_MASK \
           )


void adc_init( void )
{
    
    CLOCKS_CLK_ADC_DIV = CLOCKS_CLK_ADC_DIV_INT(3); // 144MHz/3 == 48 MHz
    CLOCKS_CLK_ADC_CTRL = CLOCKS_CLK_ADC_CTRL_ENABLE(1) 
                         |CLOCKS_CLK_ADC_CTRL_AUXSRC(0);

    RESETS_RESET_CLR = ADC_RESETS;
    while( (RESETS_RESET_DONE & ADC_RESETS) != ADC_RESETS)
    {
        /*empty polling loop*/;
    }

    const uint32_t pad_config = 
        PADS_BANK0_GPIO26_OD(1) 
        | PADS_BANK0_GPIO26_IE(0) 
        | PADS_BANK0_GPIO26_DRIVE(0) 
        | PADS_BANK0_GPIO26_PUE(0) 
        | PADS_BANK0_GPIO26_PDE(0) 
        | PADS_BANK0_GPIO26_SCHMITT(0) 
        | PADS_BANK0_GPIO26_SLEWFAST(0);
#ifdef USE_ADC_PIN_26
    PADS_BANK0_GPIO26 = pad_config;
#endif
#ifdef USE_ADC_PIN_27
    PADS_BANK0_GPIO27 = pad_config;
#endif
#ifdef USE_ADC_PIN_28
    PADS_BANK0_GPIO28 = pad_config;
#endif
#ifdef USE_ADC_PIN_29
    PADS_BANK0_GPIO29 = pad_config;
#endif
}

void adc_start_conversion( adc_channel_t channel )
{
    ADC_CS =
        ADC_CS_RROBIN(0)
       |ADC_CS_AINSEL(channel)
       |ADC_CS_EN(1)
       |ADC_CS_START_ONCE(1);
}

_Bool adc_get_result( uint16_t *result )
{
    _Bool retval = false;
    if( ADC_CS & ADC_CS_READY_MASK )
    {
        retval = true;
        *result = adc.result;
    }
    return retval;
}
