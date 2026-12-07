#include "app.h"
#include "adc.h"
#include "rcc.h"

void APP_vInit(void)
{
    /* the pot is on PA0 (ADC_CH_0): its port clock must run before GPIO config */
    if (RCC_enuPeriphClkCtrl(RCC_GPIOA, RCC_ENABLE) != RCC_OK)
    {
        APP_vErrorHandler();
    }
    if (ADC_enuInit() != ADC_OK)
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