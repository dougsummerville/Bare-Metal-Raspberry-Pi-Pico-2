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

/* Implementation of GDB stub for debugging via serial
 *
 * Assumptions
 * - all code uses MSP (PSP is not used)
 * - only hardware breakpoints are used (max of 8 breakpoints)
 * 
 * Limitations
 * -does not support modifying SP 
 * -does not support floating point to keep footprint down 
 */

#include "gdb_stub.h"
#include <stdint.h>
#include <stdbool.h>
#include <rp2350/m33.h>
#include <assert.h>
#include "system.h"

/* Start of configurable parameters*/ 
#ifndef GDB_STUB_MAX_PACKET_SIZE
#    define GDB_STUB_MAX_PACKET_SIZE 513
#endif

#ifndef GDB_STUB_IRQ_PRIO
#    define GDB_STUB_IRQ_PRIO 15
#endif

static_assert(GDB_STUB_IRQ_PRIO>=0 && GDB_STUB_IRQ_PRIO<=15,
        "GDB STUB IRQ Priority is out of range.");
/* End of configurable parameters*/

/* Requires */
extern char (*gdb_stub_getchar)( void );
extern void (*gdb_stub_putchar)( char );

/* Provides */
void DEBUGMONITOR_Handler( void );
void __attribute__ ((alias("DEBUGMONITOR_Handler"))) HARDFAULT_Handler();
void __attribute__ ((alias("DEBUGMONITOR_Handler"))) BUSFAULT_Handler();
void __attribute__ ((alias("DEBUGMONITOR_Handler"))) USAGEFAULT_Handler();

/* matches order of stacked cpu regs on stack */
typedef struct {
        uint32_t r4, r5, r6, r7, r8, r9, r10, r11;
        uint32_t r0, r1, r2, r3;
        uint32_t r12, lr, pc, xpsr;
}cpu_regs_t;
static const uint8_t gdb_to_cpu_reg_map[17] = {
8,  9, 10, 11,  0,  1,  2,  3, 4,  5,  6,  7,  12, 255, 13, 14, 15              
};
static uint32_t reg_data_in_gdb_order[17];

enum exceptions  { HARDFAULT=3, MEMMANAGE=4, BUSFAULT=5, USAGEFAULT=6, DEBUGMON=12 };
enum gdb_reasons { GDB_SIGSEGV=11, GDB_SIGBUS=7, GDB_SIGILL=4, GDB_SIGTRAP=5 };
enum gdb_bkpts   { GDB_SW_BKPT='0', GDB_HW_BKPT='1' };
#define FEATURE_UNSUPPORTED ""

#define IS_LOWERCASE_HEX(a) ( ((a)>='0' && (a)<='9') || ((a)>='a' && (a) <='f') )
static volatile bool stub_executing_mem_operation = false;
static volatile bool stub_reentered_during_mem_access   = false;
static int8_t stepping_over_bp = -1;
static int8_t continuing_past_bp = -1;
static const char hex_lut[] = "0123456789abcdef";
static volatile uint32_t * const hw_breakpoint = &M33_FP_COMP0;
static char tx_buf[GDB_STUB_MAX_PACKET_SIZE];
static char rx_buf[GDB_STUB_MAX_PACKET_SIZE];

bool is_prefix(const char *s1, const char *s2);
static uint8_t a_to_hex(char c);
static bool parse_hex(const char **p, uint32_t *out);
static void get_packet(char *buf, uint32_t max_len);
static void put_packet(const char *data);
static int set_hw_breakpoint(uint32_t addr);
static int clr_hw_breakpoint(uint32_t addr);
static void turn_off_single_stepping();
static void turn_on_single_stepping();
#define IS_32_BIT_THUMB_INSN(opcode) ((opcode & 0xF800u) >= 0xE800u) 


static void __attribute__((used)) gdb_stub(cpu_regs_t *regs)
{
    if (stub_executing_mem_operation) {
        stub_reentered_during_mem_access = true;
    //skip over faulting instruction
        const uint16_t opcode = *(const uint16_t *)regs->pc;
        regs->pc += IS_32_BIT_THUMB_INSN(opcode) ? 4u : 2u;
        return; //to stub
    }
    
    turn_off_single_stepping();

    if (continuing_past_bp >= 0) {
        hw_breakpoint[continuing_past_bp] |= 0x1u;
        continuing_past_bp = -1;
        return;
    }

    if(stepping_over_bp >= 0) {
        hw_breakpoint[stepping_over_bp] |= 0x1u;
        stepping_over_bp = -1;
    }

    uint32_t ipsr;
    __asm__ volatile ("mrs %0, ipsr" : "=r"(ipsr));

    rx_buf[0] = '?';

    do {
	    const char *reason;
        switch (rx_buf[0]) 
        {
        case '?': /*stop reply*/
            switch(ipsr)
            {
            case HARDFAULT:
            case MEMMANAGE:
                reason = "S0B";
                break;
            case BUSFAULT:
                reason = "S07";
                break;
            case USAGEFAULT:
                reason = "S07";
                break;
            default:
                reason = "S05";
                break;
            };
            put_packet(reason);
            break;

        case 'g': { /* Read registers */
            //Grab CPU regs from stack
            uint32_t orig_sp = (uint32_t)(regs + 1) + ((regs->xpsr & (1u << 9)) ? 4u : 0u);

            for (unsigned i = 0; i < 17; i++) {
                uint8_t idx = gdb_to_cpu_reg_map[i];
                reg_data_in_gdb_order[i] = (idx == 255) ? orig_sp : ((uint32_t *)regs)[idx];
            }

            const uint8_t *p = (const uint8_t *)reg_data_in_gdb_order;
            for (unsigned i = 0; i < 17 * 4; i++) {
                tx_buf[2 * i]     = hex_lut[p[i] >> 4];
                tx_buf[2 * i + 1] = hex_lut[p[i] & 0x0f];
            }
            tx_buf[17 * 4 * 2] = '\0';
            put_packet(tx_buf);
            break;
        }

        case 'G': { /* Write registers */
            const char *src = &rx_buf[1];
            bool check_data = true;
            for (unsigned i = 0; i < 17 * 4 * 2 && check_data; i++) {
                check_data = IS_LOWERCASE_HEX(src[i]);
            }
            if (!check_data || src[17 * 4 * 2] != '\0') {
                put_packet("E01");
            } else {
                uint8_t *dst = (uint8_t *)reg_data_in_gdb_order;
                for (unsigned i = 0; i < 17 * 4; i++) {
                    dst[i] = (uint8_t)((a_to_hex(src[2 * i]) << 4) | a_to_hex(src[2 * i + 1]));
                }
                for (unsigned i = 0; i < 17; i++) {
                    if (gdb_to_cpu_reg_map[i] != 255) {
                        ((uint32_t *)regs)[gdb_to_cpu_reg_map[i]] = reg_data_in_gdb_order[i];
                    }
                }
                regs->pc   &= ~1u;
                regs->xpsr |= (1u << 24);
                put_packet("OK");
            }
            break;
        }

        case 'm': /* Read memory: m<addr>,<len> */
        {
            const char *p = &rx_buf[1];
            uint32_t addr, len;
            bool pkt_valid = parse_hex(&p, &addr) && (*p++ == ',')
                          && parse_hex(&p, &len)  && (*p == '\0')
                          && (len <= (GDB_STUB_MAX_PACKET_SIZE - 1) / 2);

            if (pkt_valid) {
                const volatile uint8_t *mem = (const volatile uint8_t *)addr;
                stub_reentered_during_mem_access = false;
                stub_executing_mem_operation = true;
                for (uint32_t i = 0; i < len; i++) {
                    uint8_t b = mem[i];
                    if (stub_reentered_during_mem_access) break;
                    tx_buf[2 * i]     = hex_lut[b >> 4];
                    tx_buf[2 * i + 1] = hex_lut[b & 0x0f];
                }
                stub_executing_mem_operation = false;

                if (stub_reentered_during_mem_access) {
                    put_packet("E03"); /* bad address / bus fault */
                } else {
                    tx_buf[2 * len] = '\0';
                    put_packet(tx_buf);
                }
            } else {
                put_packet("E01");
            }
        }
        break;

        case 'M': /* Write memory: M<addr>,<len>:<hex_bytes> */
        {
            const char *p = &rx_buf[1];
            uint32_t addr, len, i;
            bool pkt_valid = parse_hex(&p, &addr) && (*p++ == ',')
                          && parse_hex(&p, &len)  && (*p++ == ':');

            for (i = 0; pkt_valid && i < len * 2; i++) {
                pkt_valid = IS_LOWERCASE_HEX(p[i]);
            }

            if (pkt_valid && p[len * 2] == '\0') {
                volatile uint8_t *mem = (volatile uint8_t *)addr;
                stub_reentered_during_mem_access = false;
                stub_executing_mem_operation = true;
                for (i = 0; i < len; i++) {
                    mem[i] = (uint8_t)((a_to_hex(p[2 * i]) << 4) | a_to_hex(p[2 * i + 1]));
                    if (stub_reentered_during_mem_access) break;
                }
                stub_executing_mem_operation = false;

                put_packet(stub_reentered_during_mem_access ? "E03" : "OK");
            } else {
                put_packet("E01");
            }
        }
        break;

        case 's': /* Single step */
            turn_on_single_stepping();
            /*if return is at bkpt, disable to get past it*/
            if ((*(const uint16_t *)regs->pc & 0xFF00u) == 0xBE00u) {
                regs->pc += 2; 
            }else{
                stepping_over_bp = clr_hw_breakpoint( regs->pc );
            }
            return;
        case 'c':  /* Continue */
        {
            /*if return is at bkpt, disable to get past it*/
            if ((*(const uint16_t *)regs->pc & 0xFF00u) == 0xBE00u) {
                regs->pc += 2; 
            }else{
                continuing_past_bp = clr_hw_breakpoint( regs->pc );
                if( continuing_past_bp >= 0 ){
                    turn_on_single_stepping(); /*so we can rearm*/
                }
            }
            /*need to skip over bkpt insns*/
            if ((*(const uint16_t *)regs->pc & 0xFF00u) == 0xBE00u) {
                regs->pc += 2; 
	    }
            return;
        }

        case 'Z': /* Insert Breakpoint */
        case 'z': /* Remove Breakpoint */
        { 
            bool is_insert = (rx_buf[0] == 'Z');
            char type = rx_buf[1];

            if (type != GDB_SW_BKPT && type != GDB_HW_BKPT) {
                put_packet(FEATURE_UNSUPPORTED); 
            } else {
                const char *p = &rx_buf[3];
                uint32_t addr;
                bool pkt_valid = (rx_buf[2] == ',') && parse_hex(&p, &addr) && (*p == ',');

                if (pkt_valid) {
                    if (is_insert) {
                        put_packet( set_hw_breakpoint(addr) >= 0 ? "OK" : "E02");
                    } else {
                        clr_hw_breakpoint(addr);
                        put_packet("OK");
                    }
                } else {
                    put_packet("E01");
                }
            }
        }
        break;

        case 'k': /* Kill -> system reset */
	    mcu_reset();
            break;

        case 'q':
            if (is_prefix("qSupported", rx_buf) ) {
                put_packet("PacketSize=200"); 
            } else {
                put_packet(FEATURE_UNSUPPORTED);
            }
            break;
        default:
            put_packet(FEATURE_UNSUPPORTED);
            break;
        }
        get_packet(rx_buf, GDB_STUB_MAX_PACKET_SIZE);
    } while (true);
}

void __attribute__((naked)) DEBUGMONITOR_Handler( void )
{
    __asm__ volatile ( 
        "push {r4-r11} \n\t"
        "mov  r0, sp   \n\t"
        "push {r4,lr}  \n\t"
        "bl   gdb_stub \n\t"
        "pop  {r4,lr}  \n\t"
        "pop  {r4-r11} \n\t"
        "bx   lr       \n\t"
    );
}

void gdb_stub_init(void)
{
    /* Trace enable and DebugMonitor Enable */
    M33_DEMCR |= M33_DEMCR_TRCENA_MASK | M33_DEMCR_MON_EN_MASK;

    /* Enable Breakpoint Unit */
    M33_FP_CTRL = M33_FP_CTRL_KEY_MASK | M33_FP_CTRL_ENABLE_MASK;

    /*Clear HW breakpoint registers in case of soft reset*/
    for(unsigned i = 0; i < 8; i++) {
        hw_breakpoint[i] = 0;
    }

    M33_SHPR3 = (M33_SHPR3 & 0xFFFFFF00 ) | (GDB_STUB_IRQ_PRIO << 4);
}

bool is_prefix(const char *s1, const char *s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *s1 == '\0';
}

static uint8_t a_to_hex(char c) {
    //assumes c is valid lowercase hex
    uint8_t retval;
    if (c >= '0' && c <= '9') {retval = c - '0';}
    else {retval= c - 'a' + 10;}
    return retval;
}

static bool parse_hex(const char **p, uint32_t *out) {
    uint32_t val = 0;
    const char *s = *p;
    if (!IS_LOWERCASE_HEX(*s)) return false;
    while (IS_LOWERCASE_HEX(*s)) {
        val = (val << 4) | a_to_hex(*s++);
    }
    *out = val;
    *p = s;
    return true;
}

static void get_packet(char *buf, uint32_t max_len) {
    enum {PKT_START, PKT_BODY, CRC0, CRC1, PKT_RECEIVED} state=PKT_START;
    uint8_t chk_sum;
    uint32_t bytes_received;
    bool crc_match;
    while( state != PKT_RECEIVED )
    {
        char c=gdb_stub_getchar();
        switch(state ) {
            case PKT_START:
                if( c == '$' ){
                    state=PKT_BODY;
                    chk_sum=0;
                    bytes_received=0;
                }
                break;
            case PKT_BODY:
                if( c == '#' ) { //end of packet
                    buf[bytes_received]='\0';
                    state=CRC0;
                }
                else if( c == '$' ){ //error restart packet
                    chk_sum=0;
                    bytes_received=0;
                }
                else {
                    chk_sum += (uint8_t)c;
                    buf[bytes_received++]=c;
                    if( bytes_received == max_len - 1){ 
                        gdb_stub_putchar('-');
                        state=PKT_START;
                    }
                }
                break;
            case CRC0:
                crc_match = c == hex_lut[chk_sum>>4];
                state=CRC1;
                break;
            case CRC1:
                crc_match &= (c == hex_lut[chk_sum&0x0f]);
                if( crc_match ){
                    gdb_stub_putchar('+');
                    state=PKT_RECEIVED;
                }else{
                    gdb_stub_putchar('-');
                    state=PKT_START;
                }
                break;
            case PKT_RECEIVED:
        break;
                //should not be reached since loop exits
        }
    }
}

static void put_packet(const char *data) {
    bool packet_sent=false;
    while(!packet_sent)
    {
        uint8_t csum = 0;
        gdb_stub_putchar('$');
        for(const char *p = data; *p; p++){
            gdb_stub_putchar(*p);
            csum += (uint8_t)*p;
        }
        gdb_stub_putchar('#');
        gdb_stub_putchar(hex_lut[(csum >> 4) & 0xF]);
        gdb_stub_putchar(hex_lut[csum & 0xF]);

        packet_sent = (gdb_stub_getchar() == '+');
    }
}

static int breakpoint_is_set(uint32_t addr){
    int bp_set=-1;
    addr = addr | 0x1; //enabled breakpoint value
    for (int i = 0; i < 8 && -1==bp_set; i++) {
        if( hw_breakpoint[i] == addr ){
            bp_set=i;
        }
    }
    return bp_set;
}

static int set_hw_breakpoint(uint32_t addr) {
    int bp_set = breakpoint_is_set( addr );
    for (int i = 0; i < 8 && -1==bp_set; i++) {
        if( !(hw_breakpoint[i] & 1u) ){
            hw_breakpoint[i] = addr | 1u;
            bp_set=i;
        }
    }
    return bp_set;
}

static int clr_hw_breakpoint(uint32_t addr) {
    int bp_set = breakpoint_is_set( addr );
    if( bp_set >= 0 ){
            hw_breakpoint[bp_set] &= ~1u;
    }
    return bp_set;
}

static void turn_off_single_stepping(){
    M33_DEMCR &= ~M33_DEMCR_MON_STEP_MASK;
}

static void turn_on_single_stepping(){
    M33_DEMCR |= M33_DEMCR_MON_STEP_MASK;
}
