/*
 * dht20.h
 *
 *  Created on: Nov 20, 2026
 *      Author: ADMIN
 */

#ifndef INC_DHT20_H_
#define INC_DHT20_H_

#include "main.h"
#include <stdint.h>

#define DHT20_ADDR   (0x38 << 1)

void    dht20_init(void);
void    dht20_start(void);
void    dht20_read(void);
int32_t dht20_get_temperature(void);
int32_t dht20_get_humidity(void);
uint8_t dht20_is_valid(void);

#endif /* INC_DHT20_H_ */
