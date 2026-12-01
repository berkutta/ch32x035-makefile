#ifndef HAL_I2C_H
#define HAL_I2C_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum
{
    HAL_I2C_OK = 0,
    HAL_I2C_NACK,
    HAL_I2C_TIMEOUT,
    HAL_I2C_BUS_ERROR,
    HAL_I2C_INVALID_ARGUMENT
} hal_i2c_result_t;

void hal_i2c_init(void);
hal_i2c_result_t hal_i2c_probe(uint8_t seven_bit_address);
hal_i2c_result_t hal_i2c_write(uint8_t seven_bit_address,
                               uint8_t control,
                               const uint8_t *data,
                               size_t length);

#endif
