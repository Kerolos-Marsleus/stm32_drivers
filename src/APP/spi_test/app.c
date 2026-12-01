#include "app.h"
#include "rcc.h"
#include "spi.h"
#include "spi_cfg.h"
#include <stddef.h>

static const uint8_t tx[8] = {1, 2, 3, 4, 5, 6, 7, 8};
static uint8_t       rx[8];
static void APP_vSpiDone(void) {  }

/* in APP_vInit, after SPI_enuInit */

void APP_vInit(void)
{
    if (RCC_enuPeriphClkCtrl(RCC_GPIOB, RCC_ENABLE) != RCC_OK)
    {
        APP_vErrorHandler();
    }
    (void)SPI_enuInit();
    // uint16_t rx = 0U;
    // (void)SPI_enuTransferByte(SPI_LOOPBACK, 0xA5U, &rx);
    if (SPI_enuTransferAsync(SPI_LOOPBACK, tx, rx, 8U, APP_vSpiDone) != SPI_OK) { APP_vErrorHandler(); }
    APP_vErrorHandler();
}

void APP_vErrorHandler(void)
{
    while (1)
    {
    }
}