#ifndef INC_DHT20_H_
#define INC_DHT20_H_

#include "main.h"
#include <stdint.h>

#define DHT20_I2C_ADDR      (0x38 << 1)

typedef struct {
    float temperature;
    float humidity;
    uint8_t is_valid;
} DHT20_Data_t;

void dht20_init(I2C_HandleTypeDef *hi2c);

void dht20_read_task(void);

DHT20_Data_t dht20_get_data(void);

#endif
