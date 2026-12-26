#include "app.h"
#include "i2c.h"
#include "rcc.h"
#define APP_I2C_ADDR    (0x27U)
#define APP_TEST_COUNT  (2U)
#define APP_DELAY_LOOPS (20000U)

static volatile I2C_errCode_t APP_i2cStatus   = I2C_ERROR_COUNT;
static volatile I2C_errCode_t APP_startStatus = I2C_ERROR_COUNT;
static volatile uint8_t       APP_done;
static volatile uint8_t       APP_finished;

static const uint8_t     APP_au8Tx[APP_TEST_COUNT] = {0xF0U, 0x50U};
static uint8_t           APP_rxByte;
static volatile uint8_t  APP_au8Result[APP_TEST_COUNT];
static volatile uint16_t APP_au16Sr2[APP_TEST_COUNT];

static void APP_vI2cDone(I2C_errCode_t status, uint32_t context)
{
    (void)context;
    APP_i2cStatus = status;
    APP_done      = 1U;
}

static void APP_vWaitDone(void)
{
    if (APP_startStatus != I2C_OK)
    {
        APP_vErrorHandler();
    }
    while (APP_done == 0U)
    {
    }
    APP_done = 0U;
    if (APP_i2cStatus != I2C_OK)
    {
        APP_vErrorHandler();
    }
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

    for (uint32_t i = 0U; i < APP_TEST_COUNT; ++i)
    {
        uint16_t sr1 = 0U;
        uint16_t sr2 = 0U;

        APP_startStatus = I2C_enuSendAsync(I2C_SENSOR, APP_I2C_ADDR, &APP_au8Tx[i], 1U, I2C_NO_STOP,
                                           APP_vI2cDone, 0U);
        APP_vWaitDone();

        for (volatile uint32_t delay = 0U; delay < APP_DELAY_LOOPS; ++delay)
        {
        }
        if (I2C_enuGetFlags(I2C_SENSOR, &sr1, &sr2) != I2C_OK)
        {
            APP_vErrorHandler();
        }
        APP_au16Sr2[i] = sr2;

        APP_startStatus = I2C_enuReceiveAsync(I2C_SENSOR, APP_I2C_ADDR, &APP_rxByte, 1U, I2C_STOP,
                                              APP_vI2cDone, 0U);
        APP_vWaitDone();
        APP_au8Result[i] = APP_rxByte;
    }
    APP_finished = 1U;
}
void APP_vErrorHandler(void)
{
    while (1)
    {
    }
}