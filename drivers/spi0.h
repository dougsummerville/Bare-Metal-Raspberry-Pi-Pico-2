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
#ifndef SPI0_H
#define SPI0_H
#include <stdbool.h>
#include <stdint.h>
typedef enum {SPI_MODE_0, SPI_MODE_1, SPI_MODE_2, SPI_MODE_3} spi_mode_t;
#include <stdint.h>

typedef enum {
    SPI_CPOL_LOW  = 0,
    SPI_CPOL_HIGH = 1
} spi_cpol_t;

typedef enum {
    SPI_CPHA_1EDGE = 0,
    SPI_CPHA_2EDGE = 1
} spi_cpha_t;

typedef union {
    spi_mode_t num;
    struct {
        // Assumes little endian
        uint8_t cpha     : 1; 
        uint8_t cpol     : 1; 
    };
} spi_mode_config_t;


typedef struct {
    uint16_t freq_khz;
    spi_mode_config_t mode;
    uint8_t num_data_bits; //allowable values 4-16
    
} spi_config_t;

//void spi0_init( void );
bool spi0_init( const spi_config_t config);
bool spi0_write( uint8_t x);
bool spi0_read( uint8_t *x);

#define SPI_OUTPUT_PIN(loc_) { \
    .loc     = (loc_), \
    .mode    = GPIO_MODE_OUT, \
    .init    = GPIO_INIT_NONE, \
    .slew    = GPIO_SLEW_LOW, \
    .schmitt = GPIO_SCHMITT_NONE, \
    .pull    = GPIO_PULL_NONE, \
    .drive   = GPIO_DRIVE_STRENGTH_2MA, \
    .ie      = GPIO_INPUT_DISABLE, \
    .od      = GPIO_OUTPUT_ENABLE, \
    .func    = GPIO_FUNC_SPI \
}

#define SPI_INPUT_PIN(loc_) { \
    .loc     = (loc_), \
    .mode    = GPIO_MODE_IN, \
    .init    = GPIO_INIT_NONE, \
    .slew    = GPIO_SLEW_NONE, \
    .schmitt = GPIO_SCHMITT_NONE, \
    .pull    = GPIO_PULL_NONE, \
    .drive   = GPIO_DRIVE_STRENGTH_NONE, \
    .ie      = GPIO_INPUT_ENABLE, \
    .od      = GPIO_OUTPUT_DISABLE, \
    .func    = GPIO_FUNC_SPI \
}
#endif
