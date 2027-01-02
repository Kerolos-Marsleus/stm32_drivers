#include "app.h"
#include "hlin.h"
#include "hlin_cfg.h"
#include "rcc.h"
#include "uart.h"
#include <stddef.h>
#include <string.h>

#define APP_SHORT_DELAY (20000U)
#define APP_LONG_DELAY  (1000000U)
#define APP_FRAME_ID    (0x07U)
#define APP_FRAME_LEN   (5U)

static HLIN_inst_t APP_master;

static volatile uint8_t APP_headerDone;
static uint8_t          APP_rx[APP_FRAME_LEN];
static const uint8_t    APP_expected[APP_FRAME_LEN] = {0x55U, 0x47U, 0x11U, 0x22U, 0x85U};

static const uint8_t APP_ok[]   = "FRAME OK\r\n";
static const uint8_t APP_bad[]  = "FRAME WRONG\r\n";
static const uint8_t APP_none[] = "NO FRAME\r\n";
static const uint8_t APP_busy[] = "HLIN BUSY\r\n";

static void APP_vDelay(uint32_t loops)
{
    for (volatile uint32_t i = 0U; i < loops; ++i)
    {
    }
}

static void APP_vPrint(const uint8_t *text, uint16_t len)
{
    (void)UART_enuSendBufAsyncCh(UART_CH_2, text, len, NULL, 0U);
}

static void APP_vHeaderDone(UART_errCode_t status, uint32_t context)
{
    (void)status;
    (void)context;
    APP_headerDone = 1U;
}

static void APP_vBreakDone(UART_errCode_t status, uint32_t context)
{
    (void)status;
    (void)context;
    (void)UART_enuRecvBufAsyncCh(UART_CH_2, APP_rx, APP_FRAME_LEN, APP_vHeaderDone, 0U);
}

void APP_vInit(void)
{
    const HLIN_nodeCfg_t masterCfg = {
        .uartCfg =
            {
                .channel      = UART_CH_1,
                .baudRate     = 19200U,
                .wordLength   = UART_WORD_8BIT,
                .parity       = UART_PARITY_NONE,
                .stopBits     = UART_STOP_1,
                .direction    = UART_DIR_TX_RX,
                .oversampling = UART_OVERSAMPLING_16,
                .txPin        = {.port = GPIO_PORTA, .pin = GPIO_PIN9},
                .rxPin        = {.port = GPIO_PORTA, .pin = GPIO_PIN10},
            },
        .frames     = HLIN_masterFrames,
        .frameCount = HLIN_MASTER_FRAME_COUNT,
    };

    if (RCC_enuPeriphClkCtrl(RCC_GPIOA, RCC_ENABLE) != RCC_OK)
    {
        APP_vErrorHandler();
    }
    if (HLIN_enuCreateInst(&masterCfg, &APP_master) != HLIN_OK)
    {
        APP_vErrorHandler();
    }
    if (UART_enuInit() != UART_OK)
    {
        APP_vErrorHandler();
    }
    if (UART_enuLinEnableCh(UART_CH_2) != UART_OK)
    {
        APP_vErrorHandler();
    }
    if (UART_enuSetBreakCbfCh(UART_CH_2, APP_vBreakDone, 0U) != UART_OK)
    {
        APP_vErrorHandler();
    }
}

void APP_vRun(void)
{
    APP_headerDone       = 0U;
    HLIN_errCode_t error = HLIN_enuSendHeader(&APP_master, APP_FRAME_ID);
    APP_vDelay(APP_SHORT_DELAY);
    if (error == HLIN_BUSY)
    {
        APP_vPrint(APP_busy, sizeof(APP_busy) - 1U);
    }
    else if (APP_headerDone == 0U)
    {
        APP_vPrint(APP_none, sizeof(APP_none) - 1U);
    }
    else if (memcmp(APP_rx, APP_expected, sizeof(APP_expected)) == 0U)
    {
        APP_vPrint(APP_ok, sizeof(APP_ok) - 1U);
    }
    else
    {
        APP_vPrint(APP_bad, sizeof(APP_bad) - 1U);
    }
    APP_vDelay(APP_LONG_DELAY);
}

void APP_vErrorHandler(void)
{
    while (1)
    {
    }
}