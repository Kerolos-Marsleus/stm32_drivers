#include "app.h"
#include "rcc.h"
#include "spi.h"
#include "spi_cfg.h"
#include <stddef.h>

void APP_vInit(void)
{
    if (RCC_enuPeriphClkCtrl(RCC_GPIOB, RCC_ENABLE) != RCC_OK)
    {
        APP_vErrorHandler();
    }
    (void)SPI_enuInit();
    uint16_t rx = 0U;
    (void)SPI_enuTransferByte(SPI_LOOPBACK, 0xA5U, &rx);
    APP_vErrorHandler();
}

void APP_vErrorHandler(void)
{
    while (1)
    {
    }
}