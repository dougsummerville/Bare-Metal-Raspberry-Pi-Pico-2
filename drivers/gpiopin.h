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
#ifndef GPIO_PIN_H
#define GPIO_PIN_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
	GPIO_PIN_MODE_IN,
	GPIO_PIN_MODE_OUT,
	GPIO_PIN_MODE_INOUT,
	GPIO_PIN_MODE_OPEN_DRAIN,
	GPIO_PIN_MODE_COUNT
} gpio_mode_t;

typedef enum {
	GPIO_PIN_DRIVE_STRENGTH_2MA, 
	GPIO_PIN_DRIVE_STRENGTH_4MA, 
	GPIO_PIN_DRIVE_STRENGTH_8MA, 
	GPIO_PIN_DRIVE_STRENGTH_12MA
}gpio_pin_drive_strength_t ;

typedef enum {
	GPIO_PIN_PULL_NONE,
	GPIO_PIN_PULL_UP,
	GPIO_PIN_PULL_DOWN
}gpio_pin_pull_direction_t;

typedef enum {
	GPIO_PIN_SCHMITT_DISABLE,
	GPIO_PIN_SCHMITT_ENABLE
}gpio_pin_schmitt_t;

typedef enum {
	GPIO_PIN_SLEW_LOW=0,
	GPIO_PIN_SLEW_HIGH=1
}gpio_pin_slew_t;

typedef const struct gpio_pin gpio_pin_t;
typedef struct gpio_pin mutable_gpio_pin_t;

struct gpio_pin{
	uint8_t pin;
	gpio_mode_t mode;
	gpio_pin_drive_strength_t drive; 
	gpio_pin_slew_t slew;
	bool init;
	gpio_pin_pull_direction_t pull; 
	gpio_pin_schmitt_t schmitt;
};

#define GPIO_OUTPUT_PIN(pin_, init_, drive_, slew_) { \
	.pin=pin_, \
	.mode=GPIO_PIN_MODE_OUT, \
	.init=init_, \
	.drive=drive_, \
	.slew=slew_ \
}

#define GPIO_OPENDRAIN_PIN(pin_, drive_, slew_) { \
	.pin=pin_, \
	.mode=GPIO_PIN_MODE_OPEN_DRAIN, \
	.drive=drive_, \
	.slew=slew_ \
}

#define GPIO_INPUT_PIN(pin_, pull_, schmitt_) { \
	.pin=pin_, \
	.mode=GPIO_PIN_MODE_IN, \
	.pull=pull_, \
	.schmitt=schmitt_ \
}

#define GPIO_INOUT_PIN(pin_, pull_, schmitt_, drive_, slew_) { \
	.pin=pin_, \
	.mode=GPIO_PIN_MODE_INOUT, \
	.pull=pull_, \
	.schmitt=schmitt_, \
	.drive=drive_, \
	.slew=slew_ \
}

void gpio_subsystem_init( void );
void gpio_pin_start( const gpio_pin_t * self );
void gpio_pin_set( const gpio_pin_t * self );
void gpio_pin_clear( const gpio_pin_t * self);
void gpio_pin_toggle( const gpio_pin_t * self);
void gpio_pin_write( const gpio_pin_t * self, bool value );
bool gpio_pin_read( const gpio_pin_t * self );
void gpio_pin_output_enable( const gpio_pin_t * self );
void gpio_pin_output_disable( const gpio_pin_t * self );

typedef void (*gpio_callback_t) ( void );
typedef uint8_t gpio_pin_irq_flags_t;
gpio_pin_irq_flags_t gpio_pin_get_irq_status( const gpio_pin_t * self);
void gpio_pin_enable_irq( const gpio_pin_t * self, gpio_pin_irq_flags_t flags);
bool gpio_pin_register_irq_callback( const gpio_pin_t * pin, gpio_pin_irq_flags_t flags, void (* pcallback)( ) );


#define GPIO_PIN_IRQ_EDGE_HIGH (1<<3)
#define GPIO_PIN_IRQ_EDGE_LOW (1<<2)
#define GPIO_PIN_IRQ_LEVEL_HIGH (1<<1)
#define GPIO_PIN_IRQ_LEVEL_LOW (1<<0)


#endif
