#include "app.h"
#include "rcc.h"
#include "spi.h"
#include "hspi.h"
#include "hspi_cfg.h"
#include <stddef.h>

#define APP_XFER_LEN (8U)

static const uint8_t           APP_tx[APP_XFER_LEN] = {1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U};
static uint8_t                 APP_rx[APP_XFER_LEN];
static volatile HSPI_errCode_t APP_hspiStatus = HSPI_ERROR_COUNT; /* not called yet */

static void APP_vHspiDone(HSPI_errCode_t status)
{
    APP_hspiStatus = status; /* breakpoint here */
}

void APP_vInit(void)
{
    if (RCC_enuPeriphClkCtrl(RCC_GPIOB, RCC_ENABLE) != RCC_OK)
    {
        APP_vErrorHandler();
    }
    if (RCC_enuPeriphClkCtrl(RCC_DMA2, RCC_ENABLE) != RCC_OK)
    {
        APP_vErrorHandler();
    }
    if (SPI_enuInit() != SPI_OK)
    {
        APP_vErrorHandler();
    }
    if (HSPI_enuInit() != HSPI_OK)
    {
        APP_vErrorHandler();
    }
    if (HSPI_enuTransfer(HSPI_LOOPBACK, APP_tx, APP_rx, APP_XFER_LEN, APP_vHspiDone) != HSPI_OK)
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