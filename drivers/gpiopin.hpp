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
 * C++ wrapper for gpiopin C driver
 */

#ifndef GPIOPIN_HPP
#define GPIOPIN_HPP

extern "C" {
    #include "gpiopin.h"
}

class GpioPin {
public:
    constexpr explicit GpioPin(const gpio_pin_t& pin) : pin_(pin) {}

    static constexpr GpioPin output(
        uint8_t pin, 
        bool init = 0,
        gpio_pin_drive_strength_t drive = GPIO_PIN_DRIVE_STRENGTH_2MA,
        gpio_pin_slew_t slew = GPIO_PIN_SLEW_LOW
        ) 
        {
            return GpioPin(
                gpio_pin_t{
                    pin,
                    GPIO_PIN_MODE_OUT,
                    drive,
                    slew,
                    init,
                    GPIO_PIN_PULL_NONE,
                    GPIO_PIN_SCHMITT_NONE
                }
            );
        }
    static constexpr GpioPin input(
        uint8_t pin,
        gpio_pin_pull_direction_t pull = GPIO_PIN_PULL_NONE,
        gpio_pin_schmitt_t schmitt = GPIO_PIN_SCHMITT_DISABLE
        )
        {
            return GpioPin(
                gpio_pin_t{
                    pin,
                    GPIO_PIN_MODE_IN,
                    GPIO_PIN_DRIVE_STRENGTH_NONE,
                    GPIO_PIN_SLEW_NONE,
                    0,
                    pull,
                    schmitt
                }
            );
        }
    static constexpr GpioPin open_drain(
        uint8_t pin,
        gpio_pin_drive_strength_t drive = GPIO_PIN_DRIVE_STRENGTH_2MA,
        gpio_pin_slew_t slew = GPIO_PIN_SLEW_LOW
        ) 
        {
            return GpioPin(
                gpio_pin_t{
                    pin,
                    GPIO_PIN_MODE_OPEN_DRAIN,
                    drive,
                    slew,
                    0,
                    GPIO_PIN_PULL_NONE,
                    GPIO_PIN_SCHMITT_NONE
                }
            );
        }
    static constexpr GpioPin inout(
       uint8_t pin,
       gpio_pin_pull_direction_t pull = GPIO_PIN_PULL_NONE,
       gpio_pin_schmitt_t schmitt = GPIO_PIN_SCHMITT_DISABLE,
       bool init = false,
       gpio_pin_drive_strength_t drive = GPIO_PIN_DRIVE_STRENGTH_2MA,
       gpio_pin_slew_t slew = GPIO_PIN_SLEW_LOW
       )
       {
           return GpioPin(
               gpio_pin_t{
                   pin, GPIO_PIN_MODE_INOUT, drive, slew, init, pull, schmitt
               }
           );
       }
    void start() const { gpio_pin_start(&pin_); }
    void set() const { gpio_pin_set(&pin_); }
    void clear() const { gpio_pin_clear(&pin_); }
    void toggle() const { gpio_pin_toggle(&pin_); }
    void write(bool value) const { gpio_pin_write(&pin_, value); }
    bool read() const { return gpio_pin_read(&pin_); }
    void output_enable() const { gpio_pin_output_enable(&pin_); }
    void output_disable() const { gpio_pin_output_disable(&pin_); }

    operator bool() const { return read(); }

    const GpioPin& operator=(bool value) const {
        write(value);
        return *this;
    }
private:
    const gpio_pin_t pin_;
};
#endif
