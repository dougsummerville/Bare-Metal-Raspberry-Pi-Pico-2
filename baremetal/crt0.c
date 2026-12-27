/* Baremetal startup code for the Raspberry Pi Pico 2
 *
 * Copyright (c) 2025-2027 Douglas H. Summerville, Binghamton University 
 *
 * Permission is hereby granted, free of charge, to any person obtaining a 
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include <rp2350/clocks.h>
#include <rp2350/m33.h>
#include <rp2350/pll.h>
#include <rp2350/resets.h>
#include <rp2350/xosc.h>
#include <stdint.h>

extern uint32_t _sidata, _sdata, _edata;
extern uint32_t __bss_start__, __bss_end__;

extern void main();
extern void __libc_init_array();

#ifdef USE_NEWLIB
extern void __libc_init_array(void);
#endif

//Functions provided
static void _config_sys_clock();
static void _config_ref_clock();

void crt0()
{
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;
    while (dst < &_edata) {
        *dst++ = *src++;
    }

    dst = &__bss_start__;
    while (dst < &__bss_end__) {
        *dst++ = 0;
    }

#if defined(EXECUTE_FROM_ram) || defined(EXECUTE_FROM_ram_only) 
    RESETS_RESET_SET = RESETS_RESET_PADS_QSPI_MASK | RESETS_RESET_IO_QSPI_MASK;
#endif 
    _config_sys_clock();
    _config_ref_clock();
#ifdef USE_FPU  
    M33_CPACR |= (0xFu << 20);
    __asm__ volatile ("dsb \n isb");
#endif

#ifdef USE_NEWLIB
    __libc_init_array();
#endif

    main();

    while (1) { __asm__ volatile ("wfi"); }
}

static void _config_ref_clock()
{
    //Clock to timers and tick generators
    CLOCKS_CLK_REF_CTRL_CLR =  CLOCKS_CLK_REF_CTRL_SRC_MASK;
    CLOCKS_CLK_REF_CTRL_SET =  CLOCKS_CLK_REF_CTRL_SRC(2); //XOSC
    CLOCKS_CLK_REF_DIV = CLOCKS_CLK_REF_DIV_INT(1); //divide-by-1 for 12MHz
}
static void _config_sys_clock()
{
    //disable RESUS since it's meant for debugging
    CLOCKS_CLK_SYS_RESUS_CTRL = 0;

    //Turn on the XOSC and wait for it to stabilize
    XOSC_CTRL =  XOSC_CTRL_FREQ_RANGE(0xaa0) | XOSC_CTRL_ENABLE(0xfab) ;    
    while( ((XOSC_STATUS) & XOSC_STATUS_STABLE_MASK) == 0 )
        continue;
    

    //Bootloader may configure PLLs, so reset
    RESETS_RESET_SET  =  RESETS_RESET_PLL_SYS_MASK | RESETS_RESET_PLL_USB_MASK;
    RESETS_RESET_CLR  =  RESETS_RESET_PLL_SYS_MASK | RESETS_RESET_PLL_USB_MASK;
    while(!(RESETS_RESET_DONE & (RESETS_RESET_DONE_PLL_SYS_MASK | RESETS_RESET_PLL_USB_MASK)))
        continue;

    //switch the glitchless mux to ref
    CLOCKS_CLK_SYS_CTRL_CLR =  CLOCKS_CLK_SYS_CTRL_SRC_MASK  ;
    //poll the SELECTED register until the switch is completed
    while ((CLOCKS_CLK_SYS_SELECTED & (1<<0)) == 0)
        continue;
#ifdef CONFIG_SYS_PLL
    //config SYS PLL for 150 MHz CPU clock
    PLL_SYS_CS = PLL_SYS_CS_REFDIV(1);
    PLL_SYS_FBDIV_INT = 125; //12MHz x 125 FCO = 1500 MHz
    //disable power save bits to start PLL
    PLL_SYS_PWR_CLR = PLL_SYS_PWR_PD_MASK | PLL_SYS_PWR_VCOPD_MASK;
    //wait for PLL to lock
    while( !((PLL_SYS_CS) & PLL_SYS_CS_LOCK_MASK))
        continue;
    //config post dividers for divide-by-5-by-2, which gets PLL ouput
    //to 1500/5/2 = 150 MHz
    PLL_SYS_PRIM  =  PLL_SYS_PRIM_POSTDIV1(5) | PLL_SYS_PRIM_POSTDIV2(2);
    PLL_SYS_PWR_CLR = PLL_SYS_PWR_POSTDIVPD_MASK;
#endif
    
    /*USB PLL is configured for 144MHz for use by USB and clk sys
     * means that the ADC can run off system clock and frees up SYS PLL
     */
    RESETS_RESET_CLR  =  RESETS_RESET_PLL_USB_MASK;
    while(!(RESETS_RESET_DONE & RESETS_RESET_DONE_PLL_USB_MASK))
        continue;
    //config for 12x48MHz, disable power bits to start, and wait for lock
    PLL_USB_CS = PLL_USB_CS_REFDIV(1);
    PLL_USB_FBDIV_INT = 120; //12MHz x 96 FCO = 1440 MHz
    PLL_USB_PWR = 0;
    while( !(PLL_USB_CS & PLL_USB_CS_LOCK_MASK))
        continue;
    //config post dividers for divide-by-5-by-2, which gets PLL ouput to 144 MHz
    PLL_USB_PRIM  =  
         PLL_USB_PRIM_POSTDIV1(5) |PLL_USB_PRIM_POSTDIV2(2);

    //change the auxiliary mux select control
    //CLOCKS_CLK_SYS_CTRL_CLR = CLOCKS_CLK_SYS_CTRL_AUXSRC_MASK;
    CLOCKS_CLK_SYS_CTRL = CLOCKS_CLK_SYS_CTRL_AUXSRC(1);
    //switch the glitchless mux back to the aux mux
    CLOCKS_CLK_SYS_CTRL_SET  = CLOCKS_CLK_SYS_CTRL_SRC_MASK;
    //wait for good measure
    while( !(CLOCKS_CLK_SYS_SELECTED & (1<<1)) )
        continue;
    //Change divider to 1.0
    CLOCKS_CLK_SYS_DIV  =  CLOCKS_CLK_SYS_DIV_INT(1);

}
