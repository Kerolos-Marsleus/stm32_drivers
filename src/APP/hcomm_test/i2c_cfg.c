#include "i2c.h"
#include "i2c_cfg.h"

const I2C_cfg_t I2C_cfg[I2C_COUNT] = {
    [I2C_SENSOR] =
        {
            .channel = I2C_CH_1,
            .speed   = I2C_SPEED_STANDARD,
            .sclPin  = {.port = GPIO_PORTB, .pin = GPIO_PIN8},
            .sdaPin  = {.port = GPIO_PORTB, .pin = GPIO_PIN9},
            .af      = GPIO_AF4,
        },
};