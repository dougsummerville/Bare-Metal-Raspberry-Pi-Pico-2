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
#include <assert.h>

#define GPIO_FUNC_HSTX       ((uint8_t)0)
#define GPIO_FUNC_SPI        ((uint8_t)1)
#define GPIO_FUNC_UART       ((uint8_t)2)
#define GPIO_FUNC_I2C        ((uint8_t)3)
#define GPIO_FUNC_PWM        ((uint8_t)4)
#define GPIO_FUNC_SIO        ((uint8_t)5)
#define GPIO_FUNC_PIO0       ((uint8_t)6)
#define GPIO_FUNC_PIO1       ((uint8_t)7)
#define GPIO_FUNC_PIO2       ((uint8_t)8)
#define GPIO_FUNC_GPCK       ((uint8_t)9)
#define GPIO_FUNC_USB        ((uint8_t)10)
#define GPIO_FUNC_UART_AUX   ((uint8_t)11)
#define GPIO_FUNC_NONE       ((uint8_t)0x1f)

#define GPIO_MODE_IN ((uint8_t)0)
#define GPIO_MODE_OUT ((uint8_t)1)
#define GPIO_MODE_INOUT ((uint8_t)2)
#define GPIO_MODE_OPEN_DRAIN ((uint8_t)3)
#define GPIO_MODE_ANALOG ((uint8_t)4)
#define GPIO_MODE_DISABLED ((uint8_t)5)

#define GPIO_DRIVE_STRENGTH_NONE ((uint8_t)0)
#define GPIO_DRIVE_STRENGTH_2MA ((uint8_t)0) 
#define GPIO_DRIVE_STRENGTH_4MA ((uint8_t)1)
#define GPIO_DRIVE_STRENGTH_8MA ((uint8_t)2)
#define GPIO_DRIVE_STRENGTH_12MA ((uint8_t)3)

#define GPIO_PULL_NONE ((uint8_t)0)
#define GPIO_PULL_DOWN ((uint8_t)1)
#define GPIO_PULL_LOW ((uint8_t)1)
#define GPIO_PULL_UP ((uint8_t)2)
#define GPIO_PULL_HIGH ((uint8_t)2)

#define GPIO_SCHMITT_NONE ((uint8_t)0)
#define GPIO_SCHMITT_DISABLE ((uint8_t)0)
#define GPIO_SCHMITT_ENABLE ((uint8_t)1)

#define GPIO_SLEW_NONE ((uint8_t)0)
#define GPIO_SLEW_LOW ((uint8_t)0)
#define GPIO_SLEW_HIGH ((uint8_t)1)

#define GPIO_INIT_LOW ((uint8_t)0)
#define GPIO_INIT_HIGH ((uint8_t)1)
#define GPIO_INIT_NONE ((uint8_t)2)
#define GPIO_INIT_INPUT ((uint8_t)3)
#define GPIO_INIT_HIGH_IMPEDANCE ((uint8_t)3)

#define GPIO_INPUT_DISABLE ((uint8_t)0)
#define GPIO_INPUT_ENABLE ((uint8_t)1)

#define GPIO_OUTPUT_DISABLE ((uint8_t)1)
#define GPIO_OUTPUT_ENABLE ((uint8_t)0)

typedef const struct gpio gpio_t;
typedef struct gpio mutable_gpio_t;

struct gpio{
    uint8_t loc;
    uint8_t mode;
    uint8_t init;
    uint8_t slew:1;
    uint8_t schmitt:1;
    uint8_t pull:2;
    uint8_t drive:2;
    uint8_t ie:1;
    uint8_t od:1;
    uint8_t func:5;
};

#define GPIO_OUTPUT_PIN(loc_, init_, drive_, slew_) { \
    .loc     = (loc_), \
    .mode    = GPIO_MODE_OUT, \
    .init    = (init_), \
    .slew    = (slew_), \
    .schmitt = GPIO_SCHMITT_NONE, \
    .pull    = GPIO_PULL_NONE, \
    .drive   = (drive_), \
    .ie      = GPIO_INPUT_DISABLE, \
    .od      = GPIO_OUTPUT_ENABLE, \
    .func    = GPIO_FUNC_SIO \
}

#define GPIO_OPENDRAIN_PIN(loc_, init_, drive_, slew_) { \
    .loc     = (loc_), \
    .mode    = GPIO_MODE_OPEN_DRAIN, \
    .init    = (init_), \
    .slew    = (slew_), \
    .schmitt = GPIO_SCHMITT_NONE, \
    .pull    = GPIO_PULL_NONE, \
    .drive   = (drive_), \
    .ie      = GPIO_INPUT_DISABLE, \
    .od      = GPIO_OUTPUT_ENABLE, \
    .func    = GPIO_FUNC_SIO \
}

#define GPIO_ANALOG_PIN(loc_) { \
    .loc     = (loc_), \
    .mode    = GPIO_MODE_ANALOG, \
    .init    = GPIO_INIT_NONE, \
    .slew    = GPIO_SLEW_NONE, \
    .schmitt = GPIO_SCHMITT_NONE, \
    .pull    = GPIO_PULL_NONE, \
    .drive   = GPIO_DRIVE_STRENGTH_NONE, \
    .ie      = GPIO_INPUT_DISABLE, \
    .od      = GPIO_OUTPUT_DISABLE, \
    .func    = GPIO_FUNC_NONE \
}

//back to reset state
#define GPIO_DISABLED_PIN(loc_) { \
    .loc     = (loc_), \
    .mode    = GPIO_MODE_DISABLED, \
    .init    = GPIO_INIT_NONE, \
    .slew    = GPIO_SLEW_NONE, \
    .schmitt = GPIO_SCHMITT_NONE, \
    .pull    = GPIO_PULL_DOWN, \
    .drive   = GPIO_DRIVE_STRENGTH_NONE, \
    .ie      = GPIO_INPUT_DISABLE, \
    .od      = GPIO_OUTPUT_DISABLE, \
    .func    = GPIO_FUNC_NONE \
}
#define GPIO_INPUT_PIN(loc_, pull_, schmitt_) { \
    .loc     = (loc_), \
    .mode    = GPIO_MODE_IN, \
    .init    = GPIO_INIT_NONE, \
    .slew    = GPIO_SLEW_NONE, \
    .schmitt = (schmitt_), \
    .pull    = (pull_), \
    .drive   = GPIO_DRIVE_STRENGTH_NONE, \
    .ie      = GPIO_INPUT_ENABLE, \
    .od      = GPIO_OUTPUT_DISABLE, \
    .func    = GPIO_FUNC_SIO \
}

#define GPIO_INOUT_PIN(loc_, init_, pull_, schmitt_, drive_, slew_) { \
    .loc     = (loc_), \
    .mode    = GPIO_MODE_INOUT, \
    .init    = (init_), \
    .slew    = (slew_), \
    .schmitt = (schmitt_), \
    .pull    = (pull_), \
    .drive   = (drive_), \
    .ie      = GPIO_INPUT_ENABLE, \
    .od      = GPIO_OUTPUT_ENABLE, \
    .func    = GPIO_FUNC_SIO \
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
