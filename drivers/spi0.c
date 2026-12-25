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
 * Polling SPI0 driver.  Frequency range is 281 kHz to 72 MHz
 * Assumes SPI is configured once at startup.
 */

#include "spi0.h"
#include <stdbool.h>
#include <stdint.h>
#include <rp2350/resets.h>
#include <rp2350/sio.h>
#include <rp2350/io_bank0.h>
#include <rp2350/pads_bank0.h>
#include <rp2350/spi.h>
#include <rp2350/clocks.h>

/******* Start of Configurable Stuff***********/
/******* End of Configurable Stuff***********/

#define SPI0_RESETS  RESETS_RESET_SPI0_MASK 

bool spi0_init( const spi_config_t config )
//void spi0_init()
{
    CLOCKS_CLK_PERI_CTRL_SET = CLOCKS_CLK_PERI_CTRL_ENABLE(1);
    while ( !(CLOCKS_CLK_PERI_CTRL & CLOCKS_CLK_PERI_CTRL_ENABLED_MASK)) 
    {
        /*empty polling loop*/
    }

    RESETS_RESET_CLR = SPI0_RESETS;
    while( (RESETS_RESET_DONE & SPI0_RESETS) != SPI0_RESETS)
    {
        /*empty polling loop*/
    }

    /* Smallest value os SSPCPSR is 2, which divides 144 MHz to 72 
     * SCR is set to 7 to divide further by 8 to get 9 MHz
     * which is as close to 10 MHz without going over
     */

    SPI0_SSPCPSR = 2;

//#define MOTOROLA_CPHA 1
//#define MOTOROLA_CPOL 1
//#define DATA_BITS 8
    uint32_t divider=74000/config.freq_khz;
    SPI0_SSPCR0 =
          SPI0_SSPCR0_SCR(divider-1) 
        | SPI0_SSPCR0_SPH(config.mode.cpha)
        | SPI0_SSPCR0_SPO(config.mode.cpol)
        | SPI0_SSPCR0_FRF(0)
        | SPI0_SSPCR0_DSS(config.num_data_bits-1);

    //SPI0_SSPCR1 =
          //SPI0_SSPCR1_SOD(0)
        //| SPI0_SSPCR1_MS(0)
        //| SPI0_SSPCR1_SSE(0)
        //| SPI0_SSPCR1_LBM(0);
 
    SPI0_SSPCR1_SET = SPI0_SSPCR1_SSE(1);
    return true;
}

_Bool spi0_write( uint8_t x)
{
    _Bool retval = false;
    if( SPI0_SSPSR & SPI0_SSPSR_TNF_MASK )
    {
        SPI0_SSPDR = x;
        retval = true;
    }
    return retval;
}

_Bool spi0_read( uint8_t *x)
{
    _Bool retval = false;
    if( SPI0_SSPSR & SPI0_SSPSR_RNE_MASK )
    {
        *x = SPI0_SSPDR;
        retval = true;
    }
    return retval;
}

