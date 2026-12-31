/* RP2350 Startup Sequence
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

#include <rp2350/resets.h>
#include <stdint.h>
#include <rp2350/m33.h>
#include "system.h"

static void DEFAULT_Handler( void );
void (* const vector_table[])( void );
extern uint32_t __stack;
extern uint32_t _sitext, _stext, _etext;
extern uint32_t _sidata, _sdata, _edata;
extern void crt0( void );

#define INITIAL_RESETS \
    (~(RESETS_RESET_PADS_QSPI_MASK | RESETS_RESET_IO_QSPI_MASK))

static void __attribute__ ((section(".init"))) system_entry_point( void )
{
    RESETS_RESET=INITIAL_RESETS;
#ifdef EXECUTE_FROM_ram
    uint32_t *from=&_sitext;
    uint32_t *to=&_stext; 
    while( to < &_etext )
        *to++=*from++;
    M33_VTOR = (uint32_t) vector_table;
#endif
    crt0( );
}

#ifdef EXECUTE_FROM_ram
void (*__init_vectors__[])( void ) __attribute__ ((section(".init_vector"))) =  
{
    (void (*)( void))&__stack, 
    &system_entry_point,
    DEFAULT_Handler,
    DEFAULT_Handler
};
#endif

void __attribute__ ((weak, alias("DEFAULT_Handler"))) NMI_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) SYSTICK_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) MEMMANAGE_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) BUSFAULT_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) USAGEFAULT_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) SVC_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) DEBUGMONITOR_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) HARDFAULT_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) PENDSV_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) TIMER0_IRQ_0_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) TIMER0_IRQ_1_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) TIMER0_IRQ_2_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) TIMER0_IRQ_3_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) TIMER1_IRQ_0_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) TIMER1_IRQ_1_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) TIMER1_IRQ_2_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) TIMER1_IRQ_3_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) PWM_IRQ_WRAP_0_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) PWM_IRQ_WRAP_1_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) DMA_IRQ_0_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) DMA_IRQ_1_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) DMA_IRQ_2_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) DMA_IRQ_3_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) USBCTRL_IRQ_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) PIO0_IRQ_0_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) PIO0_IRQ_1_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) PIO1_IRQ_0_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) PIO1_IRQ_1_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) PIO2_IRQ_0_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) PIO2_IRQ_1_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) IO_IRQ_BANK0_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) IO_IRQ_BANK0_NS_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) IO_IRQ_QSPI_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) IO_IRQ_QSPI_NS_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) SIO_IRQ_FIFO_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) SIO_IRQ_BELL_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) SIO_IRQ_FIFO_NS_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) SIO_IRQ_BELL_NS_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) SIO_IRQ_MTIMECMP_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) CLOCKS_IRQ_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) SPI0_IRQ_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) SPI1_IRQ_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) UART0_IRQ_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) UART1_IRQ_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) ADC_IRQ_FIFO_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) I2C0_IRQ_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) I2C1_IRQ_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) OTP_IRQ_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) TRNG_IRQ_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) PROC0_IRQ_CTI_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) PROC1_IRQ_CTI_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) PLL_SYS_IRQ_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) PLL_USB_IRQ_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) POWMAN_IRQ_POW_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) POWMAN_IRQ_TIMER_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) SPARE_IRQ_0_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) SPARE_IRQ_1_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) SPARE_IRQ_2_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) SPARE_IRQ_3_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) SPARE_IRQ_4_Handler( void );
void __attribute__ ((weak, alias("DEFAULT_Handler"))) SPARE_IRQ_5_Handler( void );

static void DEFAULT_Handler( void ) 
{
#ifdef DEBUG
    __BKPT(0);
    while(1){
    /* empty polling loop */
    }
#else
    mcu_reset();
#endif
}

noreturn void mcu_reset()
{
    __disable_irq();
    M33_AIRCR = (0x05FA0000u | M33_AIRCR_SYSRESETREQ_MASK);
    while(1){
        /* empty loop */
    }
}


#define RESERVED ((void (*)( void ))0x44565352) //ASCII RSVD
void (* const vector_table[])( void ) __attribute__ ((used,section(".vector_table"))) =  
{
    (void (*)( void ) )&__stack, // Initial stack pointer
    &system_entry_point,// Reset handler
    NMI_Handler, //NMI
    HARDFAULT_Handler, //HardFault
    MEMMANAGE_Handler, //MPU Access Violation
    BUSFAULT_Handler, //Bus errors
    USAGEFAULT_Handler, //undefined insn, div 0, stack ovf
    RESERVED,
    RESERVED,
    RESERVED,
    RESERVED,
    SVC_Handler, //SVC
    DEBUGMONITOR_Handler, //debug events
    RESERVED,
    PENDSV_Handler, //PendSV
    SYSTICK_Handler, //SysTick
    TIMER0_IRQ_0_Handler, //IRQ0
    TIMER0_IRQ_1_Handler, //IRQ1
    TIMER0_IRQ_2_Handler, //IRQ2
    TIMER0_IRQ_3_Handler, //IRQ3
    TIMER1_IRQ_0_Handler, //IRQ4
    TIMER1_IRQ_1_Handler, //IRQ5
    TIMER1_IRQ_2_Handler, //IRQ6
    TIMER1_IRQ_3_Handler, //IRQ7
    PWM_IRQ_WRAP_0_Handler, //IRQ8
    PWM_IRQ_WRAP_1_Handler, //IRQ9
    DMA_IRQ_0_Handler, //IRQ10
    DMA_IRQ_1_Handler, //IRQ11
    DMA_IRQ_2_Handler, //IRQ12
    DMA_IRQ_3_Handler, //IRQ13
    USBCTRL_IRQ_Handler, //IRQ14
    PIO0_IRQ_0_Handler, //IRQ15
    PIO0_IRQ_1_Handler, //IRQ16
    PIO1_IRQ_0_Handler, //IRQ17
    PIO1_IRQ_1_Handler, //IRQ18
    PIO2_IRQ_0_Handler, //IRQ19
    PIO2_IRQ_1_Handler, //IRQ20
    IO_IRQ_BANK0_Handler, //IRQ21
    IO_IRQ_BANK0_NS_Handler, //IRQ22
    IO_IRQ_QSPI_Handler, //IRQ23
    IO_IRQ_QSPI_NS_Handler, //IRQ24
    SIO_IRQ_FIFO_Handler, //IRQ25
    SIO_IRQ_BELL_Handler, //IRQ26
    SIO_IRQ_FIFO_NS_Handler, //IRQ27
    SIO_IRQ_BELL_NS_Handler, //IRQ28
    SIO_IRQ_MTIMECMP_Handler, //IRQ29
    CLOCKS_IRQ_Handler, //IRQ30
    SPI0_IRQ_Handler, //IRQ31
    SPI1_IRQ_Handler, //IRQ32
    UART0_IRQ_Handler, //IRQ33
    UART1_IRQ_Handler, //IRQ34
    ADC_IRQ_FIFO_Handler, //IRQ35
    I2C0_IRQ_Handler, //IRQ36
    I2C1_IRQ_Handler, //IRQ37
    OTP_IRQ_Handler, //IRQ38
    TRNG_IRQ_Handler, //IRQ39
    PROC0_IRQ_CTI_Handler, //IRQ40
    PROC1_IRQ_CTI_Handler, //IRQ41
    PLL_SYS_IRQ_Handler, //IRQ42
    PLL_USB_IRQ_Handler, //IRQ43
    POWMAN_IRQ_POW_Handler, //IRQ44
    POWMAN_IRQ_TIMER_Handler, //IRQ45
    SPARE_IRQ_0_Handler, //IRQ46
    SPARE_IRQ_1_Handler, //IRQ47
    SPARE_IRQ_2_Handler, //IRQ48
    SPARE_IRQ_3_Handler, //IRQ49
    SPARE_IRQ_4_Handler, //IRQ50
    SPARE_IRQ_5_Handler  //IRQ51
};
//There is no CRC on Pico2.  Linked block list must be present.  Using single self-linked block.
const uint32_t __attribute__((used,section (".start_block"))) __pico2_start_block[5]
={  0xFFFFDED3,
    0x10210142, //change 2 to 1 for non-secure
    0x000001FF,
    0x00000000, //(uint32_t)&__block_loop_link_forward, //end_block - start_block
    0xAB123579
};
