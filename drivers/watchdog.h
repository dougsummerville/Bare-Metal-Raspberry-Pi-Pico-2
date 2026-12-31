#ifndef WATCHDOG_H
#define WATCHDOG_H
#include "stdint.h"

#define watchdog_kick watchdog_feed
void watchdog_init( uint32_t reload_us);
void watchdog_feed( void );
void watchdog_enable( void );

#endif
