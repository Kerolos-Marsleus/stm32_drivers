#include "rcc.h"
#include "uart.h"

#define APP_SHORT_DELAY (20000U)
#define APP_LONG_DELAY  (1000000U)

static volatile uint8_t APP_breakCount;

static const uint8_t APP_zero[] = {0x00U};
static const uint8_t APP_ok[]   = "BREAK OK\r\n";
static const uint8_t APP_none[] = "NO BREAK\r\n";
static const uint8_t APP_fake[] = "0x00 SEEN AS BREAK\r\n";
static const uint8_t APP_pass[] = "0x00 IGNORED\r\n";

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

static void APP_vBreakDone(UART_errCode_t status, uint32_t context)
{
    (void)context;
    if (status == UART_OK)
    {
        APP_breakCount++;
    }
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
    if (UART_enuLinEnableCh(UART_CH_1) != UART_OK)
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
        APP_breakCount = 0U;
        (void)UART_enuSendBreakCh(UART_CH_1);
        APP_vDelay(APP_SHORT_DELAY);
        if (APP_breakCount == 1U)
        {
            (void)UART_enuSendBufAsyncCh(UART_CH_2, APP_ok, sizeof(APP_ok) - 1U, APP_vSent, 0U);
        }
        else
        {
            (void)UART_enuSendBufAsyncCh(UART_CH_2, APP_none, sizeof(APP_none) - 1U, APP_vSent, 0U);
        }
        APP_vDelay(APP_LONG_DELAY);

        APP_breakCount = 0U;
        (void)UART_enuSendBufAsyncCh(UART_CH_1, APP_zero, sizeof(APP_zero), APP_vSent, 0U);
        APP_vDelay(APP_SHORT_DELAY);
        if (APP_breakCount == 0U)
        {
            (void)UART_enuSendBufAsyncCh(UART_CH_2, APP_pass, sizeof(APP_pass) - 1U, APP_vSent, 0U);
        }
        else
        {
            (void)UART_enuSendBufAsyncCh(UART_CH_2, APP_fake, sizeof(APP_fake) - 1U, APP_vSent, 0U);
        }
        APP_vDelay(APP_LONG_DELAY);
    }
}