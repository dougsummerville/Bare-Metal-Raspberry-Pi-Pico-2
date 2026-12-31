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

/* Simple test program for SPI0 driver.  Reads a register from a SPI device 
 *
 * Build command: 
 * USE_NEWLIB=1 LIBS="usbcdc.o spi0.o gpio.o" make spi0_example.uf2
 */

#include "usbcdc.h"
#include "spi0.h"
#include "gpio.h"
#include <stdio.h>
#include <stdint.h>
#include "system.h"

#define REG_NUM 0x8F
#define DUMMY_BYTE 0

int (* _stdin_getchar)( ) = usbcdc_console_getchar;
int (* _stdout_putchar)( int c) = usbcdc_console_putchar;

/* Motorola Mode can be specified using either the mode number, e.g.
 * .mode.num=SPI_MODE_3, or Phase/Polarity, as shown below
 */
const spi_config_t spi_config=
    {.freq_khz=10000, .mode.cpha=1, .mode.cpol=1, .num_data_bits=8};


int main()
{
    static const gpio_t spi0_cs_pin = SPI_OUTPUT_PIN(1);
    static const gpio_t spi0_miso_pin = SPI_INPUT_PIN(0);
    static const gpio_t spi0_mosi_pin = SPI_OUTPUT_PIN(3);
    static const gpio_t spi0_sclk_pin = SPI_OUTPUT_PIN(2);

    __disable_irq();

    gpio_init();
    gpio_start(&spi0_cs_pin);
    gpio_start(&spi0_miso_pin);
    gpio_start(&spi0_mosi_pin);
    gpio_start(&spi0_sclk_pin);
    spi0_init(spi_config);
    usbcdc_init();

    __enable_irq();

    while(!usbcdc_is_dtr_active() )
    {
        /* empty polling loop */
    }

    //should be replaced by timer or systick delay in real application
    for( volatile uint32_t x=0; x<14400000; x++)
    {
        /* empty polling loop */
    }

    while(1) /*async loop*/
    {
        puts("Hit any key to read register...\n\r");

        char c;
        while( !usbcdc_try_getchar(&c) )
        {
            /*empty polling loop*/
        }

        spi0_write(REG_NUM);
        spi0_write(DUMMY_BYTE);

        //first read is dummy read
        uint8_t data;
        for( unsigned i=0; i<2; i++ )
        {
            while(!spi0_read(&data))
            {
                /* empty polling loop */
            }
        }
        printf("The content of the register is 0x%02x\n\r",data);
    }
}
