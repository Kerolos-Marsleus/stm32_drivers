#include "hlin.h"
#include "rcc.h"
#include "uart.h"
#include <stddef.h>

#define APP_SHORT_DELAY (20000U)
#define APP_LONG_DELAY  (1000000U)
#define APP_FRAME_ID    (0x07U)
#define APP_FRAME_PID   (0x47U)
#define APP_HEADER_LEN  (2U)

static volatile uint8_t APP_headerDone;
static uint8_t          APP_rx[APP_HEADER_LEN];

static const uint8_t APP_zero[] = {0x00U};
static const uint8_t APP_ok[]   = "HEADER OK\r\n";
static const uint8_t APP_bad[]  = "HEADER WRONG\r\n";
static const uint8_t APP_none[] = "NO HEADER\r\n";
static const uint8_t APP_busy[] = "HLIN BUSY\r\n";

static void APP_vError(void)
{
    while (1)
    {
    }
}

static void APP_vDelay(uint32_t loops)
{
    for (volatile uint32_t i = 0U; i < loops; ++i)
    {
    }
}

static void APP_vSent(UART_errCode_t status, uint32_t context)
{
    (void)context;
    (void)status;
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
    (void)UART_enuRecvBufAsyncCh(UART_CH_2, APP_rx, APP_HEADER_LEN, APP_vHeaderDone, 0U);
}

int main(void)
{
    if (RCC_enuPeriphClkCtrl(RCC_GPIOA, RCC_ENABLE) != RCC_OK)
    {
        APP_vError();
    }
    if (UART_enuInit() != UART_OK)
    {
        APP_vError();
    }
    if (HLIN_enuInitCh(UART_CH_1) != HLIN_OK)
    {
        APP_vError();
    }
    if (UART_enuLinEnableCh(UART_CH_2) != UART_OK)
    {
        APP_vError();
    }
    if (UART_enuSetBreakCbfCh(UART_CH_2, APP_vBreakDone, 0U) != UART_OK)
    {
        APP_vError();
    }

    while (1)
    {
        APP_headerDone       = 0U;
        HLIN_errCode_t error = HLIN_enuSendHeader(UART_CH_1, APP_FRAME_ID);
        APP_vDelay(APP_SHORT_DELAY);
        if (error == HLIN_BUSY)
        {
            APP_vPrint(APP_busy, sizeof(APP_busy) - 1U);
        }
        else if (APP_headerDone == 0U)
        {
            APP_vPrint(APP_none, sizeof(APP_none) - 1U);
        }
        else if ((APP_rx[0] == HLIN_SYNC_BYTE) && (APP_rx[1] == APP_FRAME_PID))
        {
            APP_vPrint(APP_ok, sizeof(APP_ok) - 1U);
        }
        else
        {
            APP_vPrint(APP_bad, sizeof(APP_bad) - 1U);
        }
        APP_vDelay(APP_LONG_DELAY);
    }
}