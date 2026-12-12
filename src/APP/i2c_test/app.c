#include "app.h"
#include "i2c.h"
#include "rcc.h"

void APP_vInit(void)
{
    if (RCC_enuPeriphClkCtrl(RCC_GPIOB, RCC_ENABLE) != RCC_OK)
    {
        APP_vErrorHandler();
    }
    if (I2C_enuInit() != I2C_OK)
    {
        APP_vErrorHandler(); 
    }
}

void APP_vErrorHandler(void)
{
    while (1)
    {
    }
}