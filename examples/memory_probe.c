/*
 * Copyright (c) 2022-2027 Douglas H. Summerville, Binghamton University 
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

/* Allows inspection of memory addresses.  
 *
 * Build Command:
 * USE_NEWLIB=1 LIBS="usbcdc.o timer0.o" make memory_probe.uf2
 *
 *
 */

#include "system.h"
#include "usbcdc.h"
#include "systick.h"
//#include "memory_probe.h"
#include "pico2_led.h"

void debug_breakpoint();
void debugger_task();
static void memory_debugger( bool run_in_foreground );



void main()
{
    __disable_irq();
    usbcdc_init();
    systick_init( 1000 );
    pico2_led_init();
    //memory_probe_init();
    __enable_irq();

    while(!usbcdc_is_dtr_active() )
    {
        /* empty polling loop */
    }
    systick_delay_ticks(1000);

    uint16_t cnt=0;

    while (1) 
    {
    while( !systick_take_tick() )
    {
    }
    if( cnt++==500 )
    {
        pico2_led_toggle();
        cnt=0;
    }
        debugger_task();
    }
}

void debug_breakpoint()
{
    memory_debugger(true);
}
void debugger_task()
{
    memory_debugger(false);
}
static unsigned strcmp( char *str1, char *str2 )
{
    uint32_t len=0;
    while( str1[len] && str1[len]==str2[len] )
    {
        len++;
    }
    return len;
}


char *strtok_space(char *str) {
    static char *next;
    char *token;

    if (str) next = str; 

    while (*next == ' ') next++;

    if (*next) {
        token = next;
        while (*next && *next != ' ') {
            next++;
        }
        if (*next == ' ') {
            *next++ = 0;
        }
    }
    else {
    token=0;
    }

    return token;
}

bool parse_hex( char *p, uint32_t *v)
{
    bool retval=false;
    *v=0;
    if( p[0] == '0' && (p[1] == 'x' || p[1] == 'X') )
        p=p+2;;
    do{
        if( *p=='\0' )
            break;
        *v=*v*16;
        if( *p >='0' && *p <= '9')
            *v=*v+(*p++-'0');
        else if( *p >='a' && *p <= 'f')
            *v=*v+(*p++-'a');
        else if( *p >='A' && *p <= 'F')
            *v=*v+(*p++-'A');
        else
        {   
            retval=false;
            break;
        }
        retval=true;
    }while(true);
    return retval;
}
bool parse_dec( char *p, uint32_t *v)
{
    bool retval=false;
    *v=0;
    do{
        if( *p=='\0' )
            break;
        *v=*v*10;
        if( *p >='0' && *p <= '9')
            *v=*v+(*p++-'0');
        else
        {   
            retval=false;
            break;
        }
        retval=true;
    }while(true);
    return retval;
}

static char *put_hex8(char *p, uint8_t val) {
    static const char hex[] = "0123456789abcdef";
    *p++ = hex[val >> 4];
    *p++ = hex[val & 0x0F];
    return p;
}
static char *put_hex16(char *p, uint16_t val) {
    p=put_hex8(p, val>>8);
    p=put_hex8(p, val & 0x0FF);
    return p;
}
static char *put_hex32(char *p, uint32_t val) {
    p=put_hex16(p, val>>16);
    p=put_hex16(p, val & 0x0FFFF);
    return p;
}

void mem_dump(uint32_t addr, uint32_t count, char *pbuf) {
    /* does not check args; pbuf must not be null*/

    char *p = pbuf;
    uint32_t start_addr = addr & ~0xFU;
    uint32_t end_addr = addr + count;

    for (uint32_t line_addr = start_addr; line_addr < end_addr; line_addr += 16) {
        p = put_hex32(p, line_addr);
        *p++ = ':';
        *p++ = ' ';

        for (uint32_t i = 0; i < 16; i++) {
            uint8_t byte = *(const volatile uint8_t *)(line_addr + i);
            p = put_hex8(p, byte);
            *p++ = ' ';
            if (i == 7) {
                *p++ = ' ';
            }
        }

        /* Canonical ASCII column (always full 16-byte row) */
        *p++ = ' ';
        *p++ = '|';
        for (uint32_t i = 0; i < 16; i++) {
            uint8_t c = *(const volatile uint8_t *)(line_addr + i);
            *p++ = (c >= 0x20 && c <= 0x7E) ? (char)c : '.';
        }
        *p++ = '|';
        *p++ = '\n';
    }

    *p = '\0';
}

void memory_debugger( bool run_in_foreground )
{
    static enum {FILL_CMD_BUF, PARSE_CMD, DO_CMD} state=FILL_CMD_BUF;
    static char cmd_buf[80];
    static char out_buf[16*80];
    static char *write_p;
    static uint8_t cmd_buf_len;
    static char *cmd, *param1, *param2;

    do
    {
        switch(state)
        {
        int c;
        case FILL_CMD_BUF:
            if( usbcdc_try_console_getchar( &c ) )
            {
                usbcdc_try_console_putchar(c);
                if( c == '\n' )
                {
                    cmd_buf[cmd_buf_len]=0;
                    cmd_buf_len=0;
                    state=PARSE_CMD;
                }
                else if(cmd_buf_len < 80-1)
                {
                    cmd_buf[cmd_buf_len++]=c;
                }
            }
            break;
        case PARSE_CMD:
            state=DO_CMD;
            write_p=out_buf;
            cmd=strtok_space(cmd_buf); 
            param1=strtok_space(0);
            param2=strtok_space(0);
            uint32_t addr, count;
            if( strcmp(cmd, "md") == 2 )
            {
                if( parse_hex( param1, &addr) )
                {
                    if( !parse_dec(param2, &count) )
                        count=1;
                    mem_dump( addr, count, out_buf );
                }    
            }
        else if( strcmp(cmd, "mw.b") == 4 || strcmp(cmd, "mw.h") == 4 || strcmp(cmd, "mw.w") == 4 )
            {
                uint32_t val;
                if( param1 != 0 && param2 != 0 && parse_hex(param1, &addr) && parse_hex(param2, &val) )
                {
                    if( cmd[3] == 'b' )
                    {
                        *(volatile uint8_t *)addr = (uint8_t)val;
                    }
                    else if( cmd[3] == 'h' )
                    {
                        *(volatile uint16_t *)addr = (uint16_t)val;
                    }
                    else if( cmd[3] == 'w' )
                    {
                        *(volatile uint32_t *)addr = val;
                    }
                    out_buf[0] = '\0';
                }
            }
        else if( strcmp(cmd, "help") == 4 )
            {
                write_p="Commands:\n"
                    "  md <addr_h> [count]    - memory dump (hex addr, dec count)\n"
                    "  mw.b <addr_h> <val_h>  - write byte (hex addr, hex val)\n"
                    "  mw.h <addr_h> <val_h>  - write halfword\n"
                    "  mw.w <addr_h> <val_h>  - write word\n"
                    "  break                  - enter foreground debugger\n"
                    "  run                    - exit foreground debugger\n"
                    "  help                   - show this message\n";
            }
            else if( strcmp(cmd,"run") == 3 )
            {
                state=FILL_CMD_BUF;
                break;
            }
            else if( strcmp(cmd,"break") == 5 )
            {
                state=FILL_CMD_BUF;
                run_in_foreground=true;
            }
            break;
        case DO_CMD:
            while(*write_p && usbcdc_try_console_putchar(*write_p))
            write_p++;
            if( !*write_p )
            {
                state=FILL_CMD_BUF;
                out_buf[0]=0;
            }
        }
    }while(run_in_foreground);
}

