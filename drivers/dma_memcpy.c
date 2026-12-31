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

/* Example driver to use DMA to perform memory copy
 *
 * Uses DMA channel 0
 *
 */

#include "dma_memcpy.h"
#include <rp2350/dma.h>
#include <rp2350/resets.h>
#include <stdint.h>
#include <stdbool.h>
#include "system.h"

/******* Start of Configurable Stuff***********/
/******* End of Configurable Stuff***********/

static bool dma_memcpy( void volatile *dest, const void *src, uint32_t n, uint8_t size);

void dma_memcpy_init( void )
{
    RESETS_RESET_CLR = RESETS_RESET_DMA_MASK;
    while( !(RESETS_RESET_DONE & RESETS_RESET_DMA_MASK))
        continue;
}

bool dma_memcpy8( uint8_t volatile *dest, const uint8_t *src, uint32_t n)
{
    return dma_memcpy(dest,src,n,0);
}

bool dma_memcpy16( uint16_t volatile *dest, const uint16_t *src, uint32_t n)
{
    return dma_memcpy(dest,src,n,1);
}

bool dma_memcpy32( uint32_t volatile *dest, const uint32_t *src, uint32_t n)
{
    return dma_memcpy(dest,src,n,2);
}

static bool dma_memcpy( void volatile *dest, const void *src, uint32_t n, uint8_t size)
{
    bool retval=false;
    if( dma_memcpy_complete() ) //issues a dmb
    {
        DMA_CH0_READ_ADDR = (uint32_t)src;
        DMA_CH0_WRITE_ADDR = (uint32_t)dest;
    
        DMA_CH0_TRANS_COUNT = DMA_CH0_TRANS_COUNT_MODE(0)
                         |DMA_CH0_TRANS_COUNT_COUNT(n);
    
        DMA_CH0_CTRL_TRIG = 
             DMA_CH0_CTRL_TRIG_READ_ERROR(1)
            |DMA_CH0_CTRL_TRIG_WRITE_ERROR(1)
            |DMA_CH0_CTRL_TRIG_SNIFF_EN(0)
            |DMA_CH0_CTRL_TRIG_BSWAP(0)
            |DMA_CH0_CTRL_TRIG_IRQ_QUIET(0)
            |DMA_CH0_CTRL_TRIG_TREQ_SEL(0x3f)
            |DMA_CH0_CTRL_TRIG_CHAIN_TO(0)
            |DMA_CH0_CTRL_TRIG_RING_SEL(0)
            |DMA_CH0_CTRL_TRIG_RING_SIZE(0)
            |DMA_CH0_CTRL_TRIG_INCR_WRITE_REV(0)
            |DMA_CH0_CTRL_TRIG_INCR_WRITE(1)
            |DMA_CH0_CTRL_TRIG_INCR_READ_REV(0)
            |DMA_CH0_CTRL_TRIG_INCR_READ(1)
            |DMA_CH0_CTRL_TRIG_DATA_SIZE(size)
            |DMA_CH0_CTRL_TRIG_HIGH_PRIORITY(0)
            |DMA_CH0_CTRL_TRIG_EN(1);

        retval=true;
    }
    return retval;
}

bool dma_memcpy_complete()
{
    bool retval=false;
    if( !( DMA_CH0_CTRL_TRIG & DMA_CH0_CTRL_TRIG_BUSY_MASK) )
    {
        retval=true;
        /* DMB not necessary on CM33.  Pipeline is strictly in order,
         * no speculative loads, branch prediction is fetch only. A
         * subsequent access to RX buffer cannot move before ready
         * of busy mask.  Because there is no DSB, it is critical that
         * rx buf be marked volatile so compiler does not reorder 
         */ 
    }
    return retval;
}
