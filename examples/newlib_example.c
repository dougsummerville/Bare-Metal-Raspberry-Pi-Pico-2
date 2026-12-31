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

/*Example program to demonstrate Newlib Nano Functionality
 *
 * Build Command:
 * USE_NEWLIB=1 LIBS="usbcdc.o timer0.o" make newlib_example.uf2
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "system.h"
#include "timer0.h"
#include "usbcdc.h"

int (* _stdin_getchar)( ) = usbcdc_console_getchar;
int (* _stdout_putchar)( int c) = usbcdc_console_putchar;

unsigned debug1;
unsigned debug2;
unsigned debug3;
unsigned debug4;

void main()
{
    static char *ptrs[1024];
    unsigned idx=0;

    __disable_irq();
    timer0_init();
    usbcdc_init();
    __enable_irq();

    while(!usbcdc_is_dtr_active() )
    {
        /* empty polling loop */
    }
    timer0_delay_us(1000000);

    puts("Hit any key to continue...\n\r");
    while(getchar() == -1);
    printf("printf works\n\r");

    puts("Hit any key to continue test...\n\r");
    char c;
    while( -1 == (c=getchar()) )
        continue;

    srand(c);
    puts("\n\rTesting malloc\n\r");
    while(1){
        ptrs[idx]=malloc(1024);
        if( ptrs[idx] > (char *)NULL ){
            idx++;
        }else{
            printf("Allocated %d 1kB Blocks\n\r", idx);
            if( idx != 0 ){
                printf("Last addr: %x \n\r", (unsigned)ptrs[idx-1]);
                puts("Freeing memory");
                do{
                    idx--;
                    free(ptrs[idx]);
                }while(idx);
            }
            break;
        }
    }
    while(1){
        ptrs[idx]=malloc(1024);
        if( ptrs[idx] != (char *)NULL ){
            idx++;
        }else{
            printf("Allocated %d 1kB Blocks\n\r", idx);
            if( idx != 0 ){
                printf("Last addr: %x \n\r", (unsigned)ptrs[idx-1]);
                puts("Freeing memory");
                do{
                    idx--;
                    free(ptrs[idx]);
                    ptrs[idx]=(char *)NULL;
                }while(idx);
            }
            break;
        }
    }
    unsigned count=0;
    while(1){
        idx=rand()%256;
        if( ptrs[idx] != (char *)NULL ){
            free(ptrs[idx]);
            ptrs[idx]=0;
        }
        else{
            count++;
            ptrs[idx]=malloc(1024+rand()%4095 + 1);
            if( ptrs[idx] <= (char *)NULL )
                break;
        }
    }
    printf("Allocated %d Random Blocks\n\r", count);
    for( idx=0; idx<1024; idx++ ){
        if( ptrs[idx] != 0 ){
            free(ptrs[idx]);
            ptrs[idx]=0;
        }
    }
    puts("Successful completion of tests.  Expect an assert next.\n\r");
    assert( 0 == 1 );
}
