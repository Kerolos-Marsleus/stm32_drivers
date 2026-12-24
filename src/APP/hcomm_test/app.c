#include "app.h"
#include "hcomm.h"
#include "rcc.h"
#include <stddef.h>
#include <string.h>

static HCOMM_inst_t  APP_uart;
static const uint8_t APP_hello[] = "HELLO HCOMM\r\n";
static const uint8_t APP_done[]  = "TX DONE\r\n";
static uint8_t       APP_rxByte;

static HCOMM_inst_t  APP_spi;
static const uint8_t APP_spiTx[] = {1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U};
static uint8_t       APP_spiRx[sizeof(APP_spiTx)];
static const uint8_t APP_spiOk[]   = "SPI OK\r\n";
static const uint8_t APP_spiFail[] = "SPI FAIL\r\n";

#define APP_I2C_DATA_MASK 0xF0U
static HCOMM_inst_t  APP_i2c;
static const uint8_t APP_i2cTx[] = {0xA8U};
static uint8_t       APP_i2cRx;
static const uint8_t APP_i2cOk[]   = "I2C OK\r\n";
static const uint8_t APP_i2cFail[] = "I2C FAIL\r\n";

static void APP_vI2cDone(HCOMM_event_t event, HCOMM_errCode_t status, HCOMM_inst_t *inst)
{
    if ((event == HCOMM_EVENT_TX_DONE) && (status == HCOMM_OK) &&
        (inst->recv(inst, &APP_i2cRx, 1U) == HCOMM_OK))
    {
        /* written now read it back */
    }
    else if ((event == HCOMM_EVENT_RX_DONE) && (status == HCOMM_OK) &&
             (APP_i2cRx & APP_I2C_DATA_MASK) == (APP_i2cTx[0] & APP_I2C_DATA_MASK))
    {
        (void)HCOMM_enuSend(&APP_uart, APP_i2cOk, sizeof(APP_i2cOk) - 1U);
    }
    else
    {
        (void)HCOMM_enuSend(&APP_uart, APP_i2cFail, sizeof(APP_i2cFail) - 1U);
    }
}

static void APP_vSpiDone(HCOMM_event_t event, HCOMM_errCode_t status, HCOMM_inst_t *inst)
{
    (void)inst;
    if ((event == HCOMM_EVENT_TRANSFER_DONE) && (status == HCOMM_OK) &&
        memcmp(APP_spiTx, APP_spiRx, sizeof(APP_spiTx)) == 0U)
    {
        (void)HCOMM_enuSend(&APP_uart, APP_spiOk, sizeof(APP_spiOk) - 1U);
    }
    else
    {
        (void)HCOMM_enuSend(&APP_uart, APP_spiFail, sizeof(APP_spiFail) - 1U);
    }
}

static void APP_vCommDone(HCOMM_event_t event, HCOMM_errCode_t status, HCOMM_inst_t *inst)
{
    static uint8_t step = 0U;

    if ((event == HCOMM_EVENT_TX_DONE) && (status == HCOMM_OK) && (step == 0U))
    {
        step = 1U;
        (void)inst->send(inst, APP_done, sizeof(APP_done) - 1U);
    }
    else if ((event == HCOMM_EVENT_TX_DONE) && (status == HCOMM_OK) && (step == 1U))
    {
        step = 2U;
        if (APP_spi.transferDma(&APP_spi, APP_spiTx, APP_spiRx, sizeof(APP_spiTx)) != HCOMM_OK)
        {
            (void)inst->send(inst, APP_spiFail, sizeof(APP_spiFail) - 1U);
        }
    }
    else if ((event == HCOMM_EVENT_TX_DONE) && (status == HCOMM_OK) && (step == 2U))
    {
        step = 3U;
        if (APP_i2c.send(&APP_i2c, APP_i2cTx, sizeof(APP_i2cTx)) != HCOMM_OK)
        {
            (void)inst->send(inst, APP_i2cFail, sizeof(APP_i2cFail) - 1U);
        }
    }
    else if ((event == HCOMM_EVENT_RX_DONE) && (status == HCOMM_OK))
    {
        (void)inst->send(inst, &APP_rxByte, 1U);
        (void)inst->recvDma(inst, &APP_rxByte, 1U);
    }
    else
    {
        /* nothing to do */
    }
}

void APP_vInit(void)
{
    const HCOMM_cfg_t cfg = {
        .protocol = HCOMM_PROTOCOL_UART,
        .device.uartCfg =
            {
                .channel      = UART_CH_2,
                .baudRate     = 9600,
                .wordLength   = UART_WORD_8BIT,
                .parity       = UART_PARITY_NONE,
                .stopBits     = UART_STOP_1,
                .direction    = UART_DIR_TX_RX,
                .oversampling = UART_OVERSAMPLING_16,
                .txPin        = {.port = GPIO_PORTA, .pin = GPIO_PIN2},
                .rxPin        = {.port = GPIO_PORTA, .pin = GPIO_PIN3},
            },
        .dmaEn = 1U,
        .txDma = {.controller = DMA_1,
                  .stream     = DMA_STREAM_6,
                  .channel    = DMA_CHANNEL_4,
                  .priority   = DMA_PRIORITY_LOW},
        .rxDma = {.controller = DMA_1,
                  .stream     = DMA_STREAM_5,
                  .channel    = DMA_CHANNEL_4,
                  .priority   = DMA_PRIORITY_MEDIUM},
    };

    if (RCC_enuPeriphClkCtrl(RCC_GPIOA, RCC_ENABLE) != RCC_OK)
    {
        APP_vErrorHandler();
    }
    if (RCC_enuPeriphClkCtrl(RCC_DMA1, RCC_ENABLE) != RCC_OK)
    {
        APP_vErrorHandler();
    }
    if (HCOMM_enuCreateInst(&cfg, &APP_uart) != HCOMM_OK)
    {
        APP_vErrorHandler();
    }
    if (HCOMM_enuSetCbf(&APP_uart, APP_vCommDone) != HCOMM_OK)
    {
        APP_vErrorHandler();
    }
    const HCOMM_cfg_t spiCfg = {
        .protocol = HCOMM_PROTOCOL_SPI,
        .device.spiCfg =
            {
                .channel   = SPI_CH_1,
                .role      = SPI_ROLE_MASTER,
                .mode      = SPI_MODE_0,
                .baud      = SPI_BAUD_DIV16,
                .frame     = SPI_FRAME_8BIT,
                .bitOrder  = SPI_MSB_FIRST,
                .nss       = SPI_NSS_SOFTWARE,
                .direction = SPI_DIR_FULL_DUPLEX,
                .format    = SPI_FORMAT_MOTOROLA,
                .crc       = SPI_CRC_DISABLED,
                .sckPin    = {.port = GPIO_PORTB, .pin = GPIO_PIN3},
                .misoPin   = {.port = GPIO_PORTB, .pin = GPIO_PIN4},
                .mosiPin   = {.port = GPIO_PORTB, .pin = GPIO_PIN5},
            },
        .dmaEn = 1U,
        .txDma = {.controller = DMA_2,
                  .stream     = DMA_STREAM_3,
                  .channel    = DMA_CHANNEL_3,
                  .priority   = DMA_PRIORITY_MEDIUM},
        .rxDma = {.controller = DMA_2,
                  .stream     = DMA_STREAM_2,
                  .channel    = DMA_CHANNEL_3,
                  .priority   = DMA_PRIORITY_HIGH},
    };
    if (RCC_enuPeriphClkCtrl(RCC_GPIOB, RCC_ENABLE) != RCC_OK)
    {
        APP_vErrorHandler();
    }
    if (RCC_enuPeriphClkCtrl(RCC_DMA2, RCC_ENABLE) != RCC_OK)
    {
        APP_vErrorHandler();
    }
    if (HCOMM_enuCreateInst(&spiCfg, &APP_spi) != HCOMM_OK)
    {
        APP_vErrorHandler();
    }
    if (HCOMM_enuSetCbf(&APP_spi, APP_vSpiDone) != HCOMM_OK)
    {
        APP_vErrorHandler();
    }
    const HCOMM_cfg_t i2cCfg = {
        .protocol = HCOMM_PROTOCOL_I2C,
        .device.i2cCfg =
            {
                .channel = I2C_CH_1,
                .speed   = I2C_SPEED_STANDARD,
                .sclPin  = {.port = GPIO_PORTB, .pin = GPIO_PIN8},
                .sdaPin  = {.port = GPIO_PORTB, .pin = GPIO_PIN9},
                .af      = GPIO_AF4,
            },
        .i2cAddr = 0x27U,
    };
    if (HCOMM_enuCreateInst(&i2cCfg, &APP_i2c) != HCOMM_OK)
    {
        APP_vErrorHandler();
    }
    if (HCOMM_enuSetCbf(&APP_i2c, APP_vI2cDone) != HCOMM_OK)
    {
        APP_vErrorHandler();
    }
    if (HCOMM_enuRecv(&APP_uart, &APP_rxByte, 1U) != HCOMM_OK)
    {
        APP_vErrorHandler();
    }
    if (HCOMM_enuSendDma(&APP_uart, APP_hello, sizeof(APP_hello) - 1U) != HCOMM_OK)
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