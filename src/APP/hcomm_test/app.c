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
        (void) APP_spi.transfer(&APP_spi,APP_spiTx, APP_spiRx, sizeof(APP_spiTx));
    }
    else if ((event == HCOMM_EVENT_RX_DONE) && (status == HCOMM_OK))
    {
        (void)inst->send(inst, &APP_rxByte, 1U);
        (void)inst->recv(inst, &APP_rxByte, 1U);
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
    };

    if (RCC_enuPeriphClkCtrl(RCC_GPIOA, RCC_ENABLE) != RCC_OK)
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
    };
    if (RCC_enuPeriphClkCtrl(RCC_GPIOB, RCC_ENABLE) != RCC_OK)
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
    if (HCOMM_enuRecv(&APP_uart, &APP_rxByte, 1U) != HCOMM_OK)
    {
        APP_vErrorHandler();
    }
    if (HCOMM_enuSend(&APP_uart, APP_hello, sizeof(APP_hello) - 1U) != HCOMM_OK)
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