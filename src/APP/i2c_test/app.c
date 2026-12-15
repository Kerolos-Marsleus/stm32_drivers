#include "app.h"
#include "i2c.h"
#include "rcc.h"

static volatile I2C_errCode_t APP_i2cStatus   = I2C_ERROR_COUNT;
static volatile I2C_errCode_t APP_startStatus = I2C_ERROR_COUNT;
static volatile I2C_errCode_t APP_flagsStatus = I2C_ERROR_COUNT;

static volatile uint16_t APP_sr1;
static volatile uint16_t APP_sr2;

static const uint8_t APP_au8Tx[1] = {0xF8U};
static uint8_t APP_au8Rx[3] = {0U};

static void APP_vReadyDone(I2C_errCode_t status, uint32_t context)
{
    (void)context;
    APP_i2cStatus = status;
    APP_flagsStatus = I2C_enuGetFlags(I2C_SENSOR, (uint16_t *)&APP_sr1, (uint16_t *)&APP_sr2);
}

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
    // APP_startStatus = I2C_enuSendAsync(I2C_SENSOR, 0x27U, APP_au8Tx, 1U, I2C_STOP, APP_vReadyDone, 0U);
    APP_startStatus = I2C_enuReceiveAsync(I2C_SENSOR, 0x27U, APP_au8Rx, 3U, I2C_STOP, APP_vReadyDone, 0U);
}

void APP_vErrorHandler(void)
{
    while (1)
    {
    }
}