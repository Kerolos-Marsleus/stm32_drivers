#include "app.h"
#include "hcomm.h"
#include "rcc.h"
#include <stddef.h>

static HCOMM_inst_t  APP_uart;
static const uint8_t APP_hello[] = "HELLO HCOMM\r\n";
static const uint8_t APP_done[]  = "TX DONE\r\n";
static uint8_t       APP_rxByte;

static void APP_vCommDone(HCOMM_event_t event, HCOMM_errCode_t status, HCOMM_inst_t *inst)
{
    static uint8_t sent = 0U;

    if ((event == HCOMM_EVENT_TX_DONE) && (status == HCOMM_OK) && (sent == 0U))
    {
        sent = 1U;
        (void)inst->send(inst, APP_done, sizeof(APP_done) - 1U);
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