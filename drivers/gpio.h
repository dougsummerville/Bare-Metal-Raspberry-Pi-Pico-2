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

/* Interface for the C gpio pin driver
 */

#ifndef GPIO_H
#define GPIO_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    GPIO_FUNC_HSTX      = 0,
    GPIO_FUNC_SPI       = 1,
    GPIO_FUNC_UART      = 2,
    GPIO_FUNC_I2C       = 3,
    GPIO_FUNC_PWM       = 4,
    GPIO_FUNC_SIO       = 5,
    GPIO_FUNC_PIO0      = 6,
    GPIO_FUNC_PIO1      = 7,
    GPIO_FUNC_PIO2      = 8,
    GPIO_FUNC_GPCK      = 9,
    GPIO_FUNC_USB       = 10,
    GPIO_FUNC_UART_AUX  = 11,
    GPIO_FUNC_NULL      = 0x1f
} gpio_function_t;

typedef enum {
    GPIO_MODE_IN,
    GPIO_MODE_OUT,
    GPIO_MODE_INOUT,
    GPIO_MODE_OPEN_DRAIN,
    GPIO_MODE_COUNT
} gpio_mode_t;

typedef enum {
    GPIO_DRIVE_STRENGTH_NONE=0,
    GPIO_DRIVE_STRENGTH_2MA=0, 
    GPIO_DRIVE_STRENGTH_4MA, 
    GPIO_DRIVE_STRENGTH_8MA, 
    GPIO_DRIVE_STRENGTH_12MA
}gpio_drive_strength_t ;

typedef enum {
    GPIO_PULL_NONE=0,
    GPIO_PULL_DOWN=1,
    GPIO_PULL_LOW=1,
    GPIO_PULL_UP=2,
    GPIO_PULL_HIGH=2
}gpio_pull_direction_t;

typedef enum {
    GPIO_SCHMITT_NONE=0,
    GPIO_SCHMITT_DISABLE=0,
    GPIO_SCHMITT_ENABLE
}gpio_schmitt_t;

typedef enum {
    GPIO_SLEW_NONE=0,
    GPIO_SLEW_LOW=0,
    GPIO_SLEW_HIGH=1
}gpio_slew_t;

typedef const struct gpio gpio_t;
typedef struct gpio mutable_gpio_t;

typedef enum {
GPIO_INIT_LOW,
GPIO_INIT_HIGH,
GPIO_INIT_NONE,
GPIO_INIT_INPUT
} gpio_init_t;

struct gpio{
    uint8_t loc;
    gpio_function_t mux;
    gpio_mode_t mode;
    gpio_drive_strength_t drive; 
    gpio_slew_t slew;
    gpio_init_t init;
    gpio_pull_direction_t pull; 
    gpio_schmitt_t schmitt;
};

#define GPIO_OUTPUT_PIN(pin_, init_, drive_, slew_) { \
    pin_, \
    GPIO_FUNC_SIO, \
    GPIO_MODE_OUT, \
    drive_, \
    slew_, \
    init_, \
    GPIO_PULL_NONE, \
    GPIO_SCHMITT_NONE \
}

#define GPIO_OPENDRAIN_PIN(pin_, init_, drive_, slew_) { \
    pin_, \
    GPIO_FUNC_SIO, \
    GPIO_MODE_OPEN_DRAIN, \
    drive_, \
    slew_, \
    init_, \
    GPIO_PULL_NONE, \
    GPIO_SCHMITT_NONE \
}

#define GPIO_INPUT_PIN(pin_, pull_, schmitt_) { \
    pin_, \
    GPIO_FUNC_SIO, \
    GPIO_MODE_IN, \
    GPIO_DRIVE_STRENGTH_NONE, \
    GPIO_SLEW_NONE, \
    GPIO_INIT_NONE, \
    pull_, \
    schmitt_ \
}

#define GPIO_INOUT_PIN(pin_, init_, pull_, schmitt_, drive_, slew_) { \
    pin_, \
    GPIO_FUNC_SIO, \
    GPIO_MODE_INOUT, \
    drive_, \
    slew_, \
    init_, \
    pull_, \
    schmitt_ \
}

void gpio_init( void );
void gpio_start( const gpio_t * self );
void gpio_set( const gpio_t * self );
void gpio_clear( const gpio_t * self);
void gpio_toggle( const gpio_t * self);
void gpio_write( const gpio_t * self, bool value );
bool gpio_read( const gpio_t * self );
void gpio_output_enable( const gpio_t * self );
void gpio_output_disable( const gpio_t * self );

typedef void (*gpio_callback_t) ( void );
typedef uint8_t gpio_irq_flags_t;
gpio_irq_flags_t gpio_get_irq_status( const gpio_t * self);
void gpio_enable_irq( const gpio_t * self, gpio_irq_flags_t flags);
bool gpio_register_irq_callback( const gpio_t * pin, gpio_irq_flags_t flags, void (* pcallback)( ) );


#define GPIO_IRQ_EDGE_HIGH (1<<3)
#define GPIO_IRQ_EDGE_LOW (1<<2)
#define GPIO_IRQ_LEVEL_HIGH (1<<1)
#define GPIO_IRQ_LEVEL_LOW (1<<0)


#endif
