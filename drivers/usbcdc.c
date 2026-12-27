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

/* USB CDC class driver for pico2
 *
 * Assumes usbpll is configured for 144 MHz
 *
 */

#include "usbcdc.h"
#include <assert.h>
#include <rp2350/resets.h>
#include <rp2350/sio.h>
#include <rp2350/io_bank0.h>
#include <rp2350/io_qspi.h>
#include <rp2350/uart.h>
#include <rp2350/clocks.h>
#include <rp2350/usb.h>
#include <rp2350/pll.h>
#include <rp2350/m33.h>

#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
#include "interrupt.h"

/******* Start of Configurable USB Stuff***********/

//IRQ Priority
#ifndef USB_IRQ_PRIORITY
#define USB_IRQ_PRIORITY 1
#endif
static_assert(
    USB_IRQ_PRIORITY >= 0 && USB_IRQ_PRIORITY <= 15,
    "USB_IRQ_PRIORITY must be 0-15"
);

//Max Packet Size
#ifndef USB_MAX_PACKET_SIZE
#define USB_MAX_PACKET_SIZE 64  //8,16,32,64 
#endif
static_assert( 
    USB_MAX_PACKET_SIZE==8 
  ||USB_MAX_PACKET_SIZE==16
  ||USB_MAX_PACKET_SIZE==32 
  ||USB_MAX_PACKET_SIZE==64,
  "USB_MAX_PACKET_SIZE must be 8 or 16 or 32 or 64"
);

//define this to use remaining USB DPSRAM for ring buffers 
//if set total buffer size cannot exceed remaining DPSRAM size (~3KiB)
#ifndef USB_RING_BUFFERS_IN_DPSRAM
#define USB_RING_BUFFERS_IN_DPSRAM
#endif

//TX buffer must have length at least 2 but should be bigger
#ifndef USB_TXBUF_SIZE
#define USB_TXBUF_SIZE 1720
#endif

static_assert( USB_TXBUF_SIZE >= 2, "USB TX Buffer must be at least 2");

//RX BUF must be at least USB_MAX_PACKET_SIZE+1
#ifndef USB_RXBUF_SIZE
#define USB_RXBUF_SIZE 1720
#endif

static_assert( USB_RXBUF_SIZE >= USB_MAX_PACKET_SIZE+1, "USB RX Buffer must be at least 1+USB_MAX_PACKET_SIZE");



static const uint8_t language_string_descriptor[4] = 
{ 
    sizeof(language_string_descriptor), 0x03,
    0x09, 0x04
};

static const uint8_t manufacturer_string_descriptor[16] =
{   
    (uint8_t)sizeof(manufacturer_string_descriptor),0x03,
    'B',0,
    'U',0,
    ' ',0,
    'E',0,
    'C',0,
    'E',0,
    '.',0
};

static const uint8_t configuration_string_descriptor[18] =
{   
    (uint8_t)sizeof(configuration_string_descriptor),0x03,
    'C',0,
    'O',0,
    'N',0,
    'F',0,
    'i',0,
    'G',0,
    '?',0,
    '.',0
};

/******* END of Configurable USB Stuff***********/

#define min(A,B) ( (A)<(B) ? (A) : (B) )
//Table lookup for Get Descriptor
#define NUM_STRING_DESCRIPTORS 3
const uint8_t * const desc_table[NUM_STRING_DESCRIPTORS] = {
    language_string_descriptor,
    manufacturer_string_descriptor,
    configuration_string_descriptor
};

static const uint8_t device_descriptor[18] = {
    sizeof(device_descriptor), // Length of this descriptor, in Bytes
    0x01, // Descriptor type = 1 indicating device descriptor
    0x10, // USB version (in BCD, lsB)
    0x01, // USB version (in BCD, msB)
    0x02, // Device class (02: communications
    0x00, // Device subclass
    0x00, // Device Protocol
    USB_MAX_PACKET_SIZE, // Maximum packet size target can process
    0x28, // Vendor ID (lsB)
    0x0d, // Vendor ID (msB)
    0x04, // Product ID (lsb)
    0x02, // Product ID (msb)
    0x01, // Device Version (lsB)
    0x00, // Device Version (msB)
    0x01, // Index of Manufacturer string descriptor
    0x00, // Index of Device string descriptor
    0x00, // Index of Serial Number string descriptor
    0x01, // Number of configurations
};

static const uint8_t config_descriptor[0x43] = {
0x09,        // bLength
0x02,        // bDescriptorType (Configuration)
0x43, 0x00,  // wTotalLength 
0x02,        // bNumInterfaces 2
0x01,        // bConfigurationValue
0x02,        // iConfiguration (String Index)
0x80,        // bmAttributes
0x32,        // bMaxPower 100mA
    //Interface 1: Control
    0x09,        // bLength
    0x04,        // bDescriptorType (Interface)
    0x00,        // bInterfaceNumber 0
    0x00,        // bAlternateSetting
    0x01,        // bNumEndpoints 1
    0x02,        // bInterfaceClass (Communication)
    0x02,        // bInterfaceSubClass (ACM
    0x01,        // bInterfaceProtocol (AT Commands)
    0x00,        // iInterface (String Index)
    //Header Functional Desc
    0x05, 0x24, 0x00, 0x10, 0x01, // (CS Interface)
    0x05, 0x24, 0x01, 0x00, 0x01, //Call Mgmt FD
    0x04, 0x24, 0x02, 0x02, //ACM FD
    0x05, 0x24, 0x06, 0x00, 0x01, //Union FD
        //EP 
        0x07,        // bLength
        0x05,        // bDescriptorType (Endpoint)
        0x81,        // bEndpointAddress (IN/D2H)
        0x03,        // bmAttributes (Interrupt)
        0x08, 0x00,  // wMaxPacketSize 8
        0xFF,        // bInterval 16 (unit depends on device speed)
    //Interface 2: DATA
    0x09,        // bLength
    0x04,        // bDescriptorType (Interface)
    0x01,        // bInterfaceNumber 1
    0x00,        // bAlternateSetting
    0x02,        // bNumEndpoints 2
    0x0A,        // bInterfaceClass (CDC)
    0x02,        // bInterfaceSubClass
    0x00,        // bInterfaceProtocol
    0x00,        // iInterface (String Index)
        //EP 2
        0x07,        // bLength
        0x05,        // bDescriptorType (Endpoint)
        0x82,        // bEndpointAddress (IN)
        0x02,        // bmAttributes (Bulk)
        USB_MAX_PACKET_SIZE, 0x00,  // wMaxPacketSize up to 64
        0x00,        // bInterval 0 (ignored)
        //EP 3
        0x07,        // bLength
        0x05,        // bDescriptorType (Endpoint)
        0x03,        // bEndpointAddress (OUT)
        0x02,        // bmAttributes (Bulk)
        0x40, 0x00,  // wMaxPacketSize 100
        0x00,        // bInterval 0 (ignored)
};


static const uint8_t line_coding[7] = {
        0x00, 0xc2, 0x01, 0x00, //115200
        0x00, //number stop 1 1.5 2
        0x00, //parity N O E M S
        0x08  //data 5,6,7,8,16
};

/*******END of Configurable USB Stuff***********/


#define USB_DPRAM_OFFSET 0x50100000
#define USBRAM_OFFSET(A) (((uint32_t)(A))&0xFFFF)
#define EP_BUF_FULL (1<<15)
#define EP_BUF_LAST (1<<14)
#define EP_DPID_1 (1<<13)
#define EP_DPID_0 (0) 
#define EP_RESET_BUFSEL (1<<12)
#define EP_STALL (1<<11)
#define EP_BUF_AVAIL (1<<10)
#define EP_XFER_LEN(V) ((V)&0x3FF)

/* Structure of DPRAM
 * 
 */
typedef struct{
    uint32_t head, tail;
    uint8_t buf[USB_TXBUF_SIZE];
} txbuf_t;
typedef struct{
    uint32_t head, tail;
    uint8_t buf[USB_RXBUF_SIZE];
} rxbuf_t;

typedef struct {
        uint32_t bytes_remaining;
        uint8_t const *source_data;
        uint8_t *buffer;
        bool data01;
} ep_state_t;

#define NUM_DATA_BUFFERS 3
#define NUM_ENDPOINTS 4
typedef struct USB_RAM_MAP{
    //EP Control Registers (EP0 space is used for setup packet
    struct{
        uint32_t in;
        uint32_t out;
    } __attribute__((packed)) ep_control_reg[16];
    //Buffer Control Registers (datasheet recommends 16b writes)
    struct{
        uint16_t in[2]; 
        uint16_t out[2];
    } __attribute__((packed)) ep_buffer_ctrl[16];
    //EP0 Buffer
    uint8_t ep0_buffer[64];
    //EP0 Opt Buffer (repurposed for device state below so marked const here)
    uint8_t const ep0_buffer_opt[64];
    //Space for data buffers.  Must be 64B aligned independent of USB_MAX_PACKET_SIZE
    //Note that everything in struct is 64B aligned, so no alignment attribute used
    uint8_t  data_buffer[NUM_DATA_BUFFERS][64]; 
    //Endpoint state
    ep_state_t ep_state[NUM_ENDPOINTS];
#ifdef USB_RING_BUFFERS_IN_DPSRAM
    //Rest is used for TX,RX Ring Buffers (should be at least 3kB left)
    txbuf_t txbuf;
    rxbuf_t rxbuf;
} usbram_t;
#else
} usbram_t;
static txbuf_t txbuf;
static rxbuf_t rxbuf;
#endif

static_assert(sizeof(usbram_t) <= 4096, "USB DPRAM exceeded. Undefine USB_RING_BUFFERS_IN_DSPRAM"
        " OR reduce USB_RXBUF_SIZE+USB_TXBUF_SIZE to less than 3072.");

#define usbram (*(volatile usbram_t *)USB_DPRAM_OFFSET)

#ifdef USB_RING_BUFFERS_IN_DPSRAM
#define rx_buffer (usbram.rxbuf)
#define tx_buffer (usbram.txbuf)
#else
#define rx_buffer (rxbuf)
#define tx_buffer (txbuf)
#endif

static uint32_t ring_next(uint32_t idx, uint32_t size)
{
    uint32_t next = idx + 1;
    return (next == size) ? 0 : next;
}

static uint32_t txhead_next( void ) { return ring_next(tx_buffer.head, USB_TXBUF_SIZE); }
static uint32_t txtail_next( void ) { return ring_next(tx_buffer.tail, USB_TXBUF_SIZE); }
static bool txbuf_is_empty( void ) { return tx_buffer.head == tx_buffer.tail; }
static bool txbuf_is_full( void )  { return txhead_next() == tx_buffer.tail; }

static uint32_t txbuf_len( void )
{
    const uint32_t h = tx_buffer.head;
    const uint32_t t = tx_buffer.tail;
    return (h - t) + (USB_TXBUF_SIZE & -(uint32_t)(h < t));
}

static uint32_t rxhead_next( void ) { return ring_next(rx_buffer.head, USB_RXBUF_SIZE); }
static uint32_t rxtail_next( void ) { return ring_next(rx_buffer.tail, USB_RXBUF_SIZE); }
static bool rxbuf_is_empty( void ) { return rx_buffer.head == rx_buffer.tail; }
static bool rxbuf_is_full( void )  { return rxhead_next() == rx_buffer.tail; }
static uint32_t rxbuf_space( void )
{
    const uint32_t h = rx_buffer.head;
    const uint32_t t = rx_buffer.tail;
    return (t - h - 1) + (USB_RXBUF_SIZE & -(uint32_t)(h >= t));
}


/*
 * Prepare a descriptor on EP2 from TX Ring buf iff there is TX data and
 * buffer free and device enumerated
 */
static void prepare_out_to_host( void )
{
    //since this is called for every putchar and every USB ISR
    //try to make common case return first
    if( txbuf_is_empty() || usbram.ep_buffer_ctrl[2].in[0] & (1<<15 ) || !usbcdc_is_enumerated() )
        return;
    uint8_t desc_len = min(USB_MAX_PACKET_SIZE, txbuf_len());
    for( unsigned i=0; i<desc_len; i++ )
    {
        usbram.ep_state[2].buffer[i]= tx_buffer.buf[tx_buffer.tail];
        tx_buffer.tail = txtail_next();
    }
    uint16_t ctrl_val=desc_len + ((usbram.ep_state[2].data01) ? 0xA000 : 0x8000);
    usbram.ep_buffer_ctrl[2].in[0] = ctrl_val;
    usbram.ep_state[2].data01 = ! usbram.ep_state[2].data01;
    usbram.ep_buffer_ctrl[2].in[0] = ctrl_val|0x0400; //available several cycles after
}


/* Create struct to represent setup packet and map it to EP_CTRL_REG[0]
 */
typedef struct {
    union{
        struct{
            uint8_t bmRequestType;
            uint8_t bRequest;
        };
        uint16_t wRequest;
};
    union{
            uint16_t wValue;
            struct{
                uint8_t wValue_L;
                uint8_t wValue_H;
            };
    };
    uint16_t wIndex;
    uint16_t wLength;    
} setup_pkt_t;

#define setup_packet (*(volatile setup_pkt_t *)USB_DPRAM_OFFSET)


static void clear_ep_state( unsigned ep)
{
        usbram.ep_state[ep].data01=0;
        usbram.ep_state[ep].bytes_remaining=0;
}

/*USB Device state struct (placed in EP0 optional buffer- up to 64B)
 */
typedef union{ 
    struct{
        uint8_t addr;
        bool dtr; 
        bool rts; 
        bool ep3_out_is_paused;
    };
    uint32_t state; //must be changed if struct above changes
} usb_device_t;
#define usb_device (*(volatile usb_device_t *)(usbram.ep0_buffer_opt))


/*Helper function to perform the frequent step of making out buffer avail and
 * toggling the enpoiints DATA01 parity
 */
static void free_ep_output_buf_and_toggle_data_sync( uint8_t ep )
{
    uint16_t ctrl_buf_reg_val = USB_MAX_PACKET_SIZE + (usbram.ep_state[ep].data01 ? 0x2000 : 0x0000); //data01 bit
    usbram.ep_buffer_ctrl[ep].out[0] = ctrl_buf_reg_val ;
    usbram.ep_state[ep].data01 = !usbram.ep_state[ep].data01; //satisfies delay before setting AVAIL
    usbram.ep_buffer_ctrl[ep].out[0] = (ctrl_buf_reg_val | 0x0400 ); //set AVAIL
}

/*Helper function to copy up to next USB_MAX_PACKET_SIZE bytes to EP IN buffer
 * and toggle the enpoiints DATA01 parity
 */
static void prepare_in_buffer_on_ep( uint8_t ep )
{
    uint8_t desc_len = min( usbram.ep_state[ep].bytes_remaining, USB_MAX_PACKET_SIZE);
    usbram.ep_state[ep].bytes_remaining -= desc_len;
    for( unsigned i=0; i<desc_len; i++ )
        usbram.ep_state[ep].buffer[i]= *(usbram.ep_state[ep].source_data++);

    uint16_t ctrl_val=desc_len + ((usbram.ep_state[ep].data01) ? 0xA000 : 0x8000);
    usbram.ep_buffer_ctrl[ep].in[0] = ctrl_val;
        usbram.ep_state[ep].data01 = ! usbram.ep_state[ep].data01;
    usbram.ep_buffer_ctrl[ep].in[0] = ctrl_val|0x0400; //available several cycles after
}


void USBCTRL_IRQ_Handler( void ) 
{
    uint32_t ints_req = USBCTRL_INTS; //read once saves repeated volatile loads
    /*Received a USB reset 
     */
    if( ints_req  & USBCTRL_INTS_BUS_RESET_MASK )
    {
        USBCTRL_SIE_STATUS_CLR = USBCTRL_SIE_STATUS_BUS_RESET_MASK;
        //reset address
        USBCTRL_ADDR_ENDP = 0;
        usb_device.addr = 0;

        //clear state
        for( unsigned i=0; i< NUM_ENDPOINTS; i++ )
            clear_ep_state(i);

        //EP3 is Bulk in need to prime RX buf
        free_ep_output_buf_and_toggle_data_sync(3);
    }

    /*OUT received from host or IN to host completed
     */
    if( ints_req & USBCTRL_INTS_BUFF_STATUS_MASK)
    {
        uint32_t ep_status = USBCTRL_BUFF_STATUS;
        USBCTRL_BUFF_STATUS_CLR = ep_status;
        
        //EP0 IN 
        if( ep_status & USBCTRL_BUFF_STATUS_EP0_IN_MASK )
        {
            //Addr is set only after SetAddress; if set, just finished Status
            //stage with old addr
            if( usb_device.addr ) 
            {
                USBCTRL_ADDR_ENDP = usb_device.addr;
                usb_device.addr=0;
            }
            else if( usbram.ep_state[0].bytes_remaining ) 
            {
                prepare_in_buffer_on_ep(0);
            }
        }
        
        //EP3 OUT is main data source from host
        if (ep_status & USBCTRL_BUFF_STATUS_EP3_OUT_MASK)
        {
            uint8_t * const pchar_cnt = (uint8_t *) &(usbram.ep_buffer_ctrl[3].out[0]); 
            uint8_t const * sdata = usbram.ep_state[3].buffer;
            uint8_t const * edata = usbram.ep_state[3].buffer + *pchar_cnt;
            while( sdata < edata )
            {
                rx_buffer.buf[rx_buffer.head] = *sdata++;
                rx_buffer.head = rxhead_next();
            }
        if( rxbuf_space() >= USB_MAX_PACKET_SIZE )
        {
            free_ep_output_buf_and_toggle_data_sync(3);
        }
        else
        {
        /*Control flow.  EP3 stalls if output buffer not freed.
         * Unstalled in getchar()
         */
            usb_device.ep3_out_is_paused=true;
        }
        }
    }

    /*Setup packet received
     */
    if( ints_req  & USBCTRL_INTS_SETUP_REQ_MASK )
    {
        USBCTRL_SIE_STATUS_CLR = USBCTRL_SIE_STATUS_SETUP_REC_MASK;

        uint8_t desc_len = 0;
        uint8_t const *desc_ptr=0;

        //if we're receiving a setup and there is still data waiting to be sent
        //something went wrong. Throw away remaining data.
        usbram.ep_state[0].data01=1;
        usbram.ep_state[0].bytes_remaining=0;

        //there may be an out stage (e.g. set line coding)
        usbram.ep_buffer_ctrl[0].out[0] = 0x2400; //DATA1

        //parse the packet
        switch( setup_packet.wRequest )
        {
        case 0x0680: //Std Dev- Get Descriptor
            switch( setup_packet.wValue_H  )
            {
            case 0x01: //device
                desc_ptr=device_descriptor;
                desc_len=sizeof(device_descriptor);
                break;
            case 0x02: //config
                desc_ptr=config_descriptor;
                desc_len = sizeof(config_descriptor);
                break;
            case 0x03: //string
                if( setup_packet.wValue_L< NUM_STRING_DESCRIPTORS )
                {
                    desc_ptr=desc_table[setup_packet.wValue_L];
                    desc_len=desc_ptr[0];
                }
                else
                    ; // STALL? Has not happened yet
                break;
            }
            break;
        case 0x0500: //Std Dev- Set Address
            usb_device.addr = setup_packet.wValue&0xff;
            //zero len status will be sent
            break;
        case 0x0102: //Clear set feature endpoint
            break;
        case 0x2021: //Class Interface Set line coding
            break;
        case 0x2221: //Class Interface Set line state
            usb_device.dtr = (setup_packet.wValue & 0x01);
            usb_device.rts = (setup_packet.wValue & 0x02);
            break;
        case 0x0900: //Std Dev- Set Config
            //zero len status will be sent
            break;
        case 0x21A1: //Class Interface Get Line Coding
            desc_ptr = line_coding;
            desc_len = sizeof(line_coding);
            break;
        }

        //Simplify code by always preparing IN packet (no harm if not needed)
        //If desc_len==0, a zero-length status packet will be generated
        usbram.ep_state[0].bytes_remaining= min(desc_len,setup_packet.wLength);
        usbram.ep_state[0].source_data = desc_ptr;
        prepare_in_buffer_on_ep(0);
    }
    prepare_out_to_host();
}

void usbcdc_init( void )
{
    /*
     * USB PLL is configured to 144 MHz in _crt0
     */

    usb_device.state=0;
    /*
     * Configure USB Clock
     */

    //Set auxsrc mux to 0 (USBPLL), Enable the clock, and wait for switch to finish
    CLOCKS_CLK_USB_CTRL  = 
         CLOCKS_CLK_USB_CTRL_AUXSRC(0) 
        |CLOCKS_CLK_USB_CTRL_ENABLE_MASK;

    while( !(CLOCKS_CLK_USB_SELECTED & 0x1) )
        continue;
    
    //Change divider to 1.0
    CLOCKS_CLK_USB_DIV  =  CLOCKS_CLK_USB_DIV_INT(3);
    
    /*
     * USB Config
     */

    //Pull USB out of reset and wait until deasserted
    RESETS_RESET_CLR = RESETS_RESET_USBCTRL_MASK;

    while(! (RESETS_RESET_DONE & RESETS_RESET_USBCTRL_MASK))
        continue;
    
    //Clear USB DPRAM (resets ring buffers as well)
    for(uint32_t i=0; i<4096/4; i++ )
        ((uint32_t *)USB_DPRAM_OFFSET)[i]=0;
        
    //Enable USB IRQ (5) and set priority, clear pending for good measure
    M33_NVIC_ISER0 = (1<<14);
    M33_NVIC_IPR3 = (M33_NVIC_IPR3 & ~ M33_NVIC_IPR3_PRI_N2_MASK) | M33_NVIC_IPR3_PRI_N2(USB_IRQ_PRIORITY); 
    M33_NVIC_ICPR0 = (1<<14);

    //connect usb to phy (should be by default)
    USBCTRL_USB_MUXING = 
         USBCTRL_USB_MUXING_TO_PHY(1) 
        |USBCTRL_USB_MUXING_SOFTCON(1);
    USBCTRL_USB_PWR = 
         USBCTRL_USB_PWR_VBUS_DETECT(1)
        |USBCTRL_USB_PWR_VBUS_DETECT_OVERRIDE_EN(1);

    //Enable controller in device mode
    USBCTRL_MAIN_CTRL = USBCTRL_MAIN_CTRL_CONTROLLER_EN(1) ;

    //IRQ enabled for endpoint 0
    USBCTRL_SIE_CTRL = USBCTRL_SIE_CTRL_EP0_INT_1BUF(1)
        | USBCTRL_SIE_CTRL_RPU_OPT_MASK;

    USBCTRL_INTE_SET = 
         USBCTRL_INTE_BUS_RESET(1)
         |USBCTRL_INTE_SETUP_REQ(1)
        |USBCTRL_INTE_BUFF_STATUS(1);
    /*
     * Set up endpoints
     */
    //EP0
    usbram.ep_state[0].buffer=(uint8_t *)usbram.ep0_buffer;
    //EP1 in is for control interface
    usbram.ep_control_reg[1].in = 
             (1<<31)  //Endpoint Enable
            |(0<<30)  //Single Buffered
            |(1<<29)  //Enable IRQ every xfer
            |(0<<28)  //No Double Buffered IRQ
            |(0<<26)  //2-bit Control Endpoint Type (CONTROL:0)
            |(0<<18)  //Reserved
            |(0<<17)  //IRQ on Stall
            |(0<<26)  //IRQ on NAK
            |USBRAM_OFFSET(usbram.data_buffer[0]);
    //NO Transfers will occur on EP1
    usbram.ep_state[1].buffer = (uint8_t *) usbram.data_buffer[0];

    //EP2 in is for bulk IN
    usbram.ep_control_reg[2].in = 
             (1<<31)  //Endpoint Enable
            |(0<<30)  //Single Buffered
            |(1<<29)  //Enable IRQ every xfer
            |(0<<28)  //No Double Buffered IRQ
            |(2<<26)  //2-bit Control Endpoint Type (BULK:2)
            |(0<<18)  //Reserved
            |(0<<17)  //IRQ on Stall
            |(0<<26)  //IRQ on NAK
            |USBRAM_OFFSET(usbram.data_buffer[1]);
    usbram.ep_state[2].buffer = (uint8_t *) usbram.data_buffer[1];
    //EP3 in is for bulk out
    usbram.ep_control_reg[3].out = 
             (1<<31)  //Endpoint Enable
            |(0<<30)  //Single Buffered
            |(1<<29)  //Enable IRQ every xfer
            |(0<<28)  //No Double Buffered IRQ
            |(2<<26)  //2-bit Control Endpoint Type (BULK:2)
            |(0<<18)  //Reserved
            |(0<<17)  //IRQ on Stall
            |(0<<26)  //IRQ on NAK
            |USBRAM_OFFSET(usbram.data_buffer[2]);
    usbram.ep_state[3].buffer = (uint8_t *) usbram.data_buffer[2];

    //enable pull-ups to signal connect to host
    USBCTRL_SIE_CTRL_SET = USBCTRL_SIE_CTRL_PULLUP_EN(1);
}

bool usbcdc_try_getchar(char *c)
{
    bool retval=0;
    if( !rxbuf_is_empty() )
    {
        retval=1;
        *c = rx_buffer.buf[rx_buffer.tail];
        rx_buffer.tail = rxtail_next();
        if (usb_device.ep3_out_is_paused && rxbuf_space() >= USB_MAX_PACKET_SIZE)
        {
            const uint32_t primask=__get_primask();
            usb_device.ep3_out_is_paused = false;
            __disable_irq();
            free_ep_output_buf_and_toggle_data_sync(3);
            __set_primask(primask);
        }
    }
    return retval;
}

static int console_filter( char c )
{
    if (c == '\r')
        c = '\n';
    return (int)(unsigned)c;
}

char usbcdc_getchar( void )
{
    char c;
    while( !usbcdc_try_getchar( &c ) )
    {
        /* empty polling loop */
    }
    return c;
}

int usbcdc_console_getchar(void)
{
    char c = usbcdc_getchar();
    return console_filter(c);
}

bool usbcdc_try_console_getchar(int *c)
{
    bool retval=false;
    char val;
    if( usbcdc_try_getchar( &val) )
    {
        *c=console_filter(val);
        retval=true;
    }
    return retval;
}


void usbcdc_putchar( char c)
{
    while( !usbcdc_try_putchar( c ) )
    {
        /* empty polling loop */
    }
}

bool usbcdc_try_putchar( char c)
{
    bool retval=false;
    if( !txbuf_is_full() )
    {
        const uint32_t primask=__get_primask();
        __disable_irq();
        tx_buffer.buf[tx_buffer.head] = c;
        tx_buffer.head = txhead_next();
        prepare_out_to_host();
        __set_primask(primask);
        retval=true;
    }
    return retval;
}

bool usbcdc_try_console_putchar( int c)
{
    bool retval=false;
    const uint8_t space_needed = (c=='\n') ? 2 : 1;
    if( rxbuf_space() >= space_needed )
    {
        usbcdc_try_putchar((char)c);
        if( c=='\n' )
            usbcdc_try_putchar('\r');
        retval=true;
    }
    return retval;
}

int usbcdc_console_putchar( int c)
{
    usbcdc_putchar((char)c);
    if( c=='\n' )
        usbcdc_putchar('\r');
    return c;
}

bool usbcdc_is_enumerated( void )
{
    return USBCTRL_ADDR_ENDP != 0 ;
}

bool usbcdc_is_dtr_active( void )
{
    return usb_device.dtr;
}

bool usbcdc_is_rts_active( void )
{
    return usb_device.rts;
}
