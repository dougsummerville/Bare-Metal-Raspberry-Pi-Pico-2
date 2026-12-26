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

#ifndef GPIO_HPP
#define GPIO_HPP

extern "C" {
    #include "gpio.h"
}

class Gpio {
public:
    constexpr explicit Gpio(const gpio_t & gpio) : gpio_(gpio) {}

    static constexpr Gpio output(
        uint8_t pin, 
        gpio_init_t init = GPIO_INIT_LOW,
        gpio_drive_strength_t drive = GPIO_DRIVE_STRENGTH_2MA,
        gpio_slew_t slew = GPIO_SLEW_LOW
        ) 
        {
            return Gpio(
                gpio_t{
                    pin,
            GPIO_FUNC_SIO,
                    GPIO_MODE_OUT,
                    drive,
                    slew,
                    init,
                    GPIO_PULL_NONE,
                    GPIO_SCHMITT_NONE
                }
            );
        }

    static constexpr Gpio output(
        uint8_t pin,
        bool init, /*overload to allow false and 0*/
        gpio_drive_strength_t drive = GPIO_DRIVE_STRENGTH_2MA,
        gpio_slew_t slew = GPIO_SLEW_LOW
    )
    {
        return output( pin, init ? GPIO_INIT_HIGH : GPIO_INIT_LOW, drive, slew);
    }

    static constexpr Gpio input(
        uint8_t pin,
        gpio_pull_direction_t pull = GPIO_PULL_NONE,
        gpio_schmitt_t schmitt = GPIO_SCHMITT_DISABLE
        )
        {
            return Gpio(
                gpio_t{
                    pin,
                    GPIO_FUNC_SIO,
                    GPIO_MODE_IN,
                    GPIO_DRIVE_STRENGTH_NONE,
                    GPIO_SLEW_NONE,
                    GPIO_INIT_NONE,
                    pull,
                    schmitt
                }
            );
        }

    static constexpr Gpio open_drain(
        uint8_t pin,
        gpio_init_t init=GPIO_INIT_NONE,
        gpio_drive_strength_t drive = GPIO_DRIVE_STRENGTH_2MA,
        gpio_slew_t slew = GPIO_SLEW_LOW
        ) 
        {
            return Gpio(
                gpio_t{
                    pin,
                    GPIO_FUNC_SIO,
                    GPIO_MODE_OPEN_DRAIN,
                    drive,
                    slew,
                    GPIO_INIT_INPUT,
                    GPIO_PULL_NONE,
                    GPIO_SCHMITT_NONE
                }
            );
        }

    static constexpr Gpio open_drain(
        uint8_t pin,
        bool init, /*overload to allow false and 0*/
        gpio_drive_strength_t drive = GPIO_DRIVE_STRENGTH_2MA,
        gpio_slew_t slew = GPIO_SLEW_LOW
    )
    {
        return open_drain( pin, init ? GPIO_INIT_HIGH : GPIO_INIT_LOW, drive, slew);
    }

    static constexpr Gpio inout(
       uint8_t pin,
       gpio_init_t init = GPIO_INIT_NONE,
       gpio_pull_direction_t pull = GPIO_PULL_NONE,
       gpio_schmitt_t schmitt = GPIO_SCHMITT_DISABLE,
       gpio_drive_strength_t drive = GPIO_DRIVE_STRENGTH_2MA,
       gpio_slew_t slew = GPIO_SLEW_LOW
       )
       {
           return Gpio(
               gpio_t{
                   pin,
                   GPIO_FUNC_SIO,
                   GPIO_MODE_INOUT,
                   drive,
                   slew,
                   init,
                   pull,
                   schmitt
               }
           );
       }

    static constexpr Gpio inout(
       uint8_t pin,
       bool init,
       gpio_pull_direction_t pull = GPIO_PULL_NONE,
       gpio_schmitt_t schmitt = GPIO_SCHMITT_DISABLE,
       gpio_drive_strength_t drive = GPIO_DRIVE_STRENGTH_2MA,
       gpio_slew_t slew = GPIO_SLEW_LOW
    )
    {
        return inout( 
            pin, 
            init ? GPIO_INIT_HIGH : GPIO_INIT_LOW,
            pull,
            schmitt,
            drive,
            slew
        );
    }
    void start() const { gpio_start(&gpio_); }
    void set() const { gpio_set(&gpio_); }
    void clear() const { gpio_clear(&gpio_); }
    void toggle() const { gpio_toggle(&gpio_); }
    void write(bool value) const { gpio_write(&gpio_, value); }
    bool read() const { return gpio_read(&gpio_); }
    void output_enable() const { gpio_output_enable(&gpio_); }
    void output_disable() const { gpio_output_disable(&gpio_); }

    operator bool() const { return read(); }

    const Gpio& operator=(bool value) const {
        write(value);
        return *this;
    }
private:
    const gpio_t gpio_;
};
#endif
