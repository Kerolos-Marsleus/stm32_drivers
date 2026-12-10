#include "app.h"
#include "adc.h"
#include "rcc.h"
#include "hadc.h"

static volatile ADC_errCode_t APP_adcStatus = ADC_ERROR_COUNT;
static volatile uint16_t      APP_adcValue  = 0U;

static void APP_vAdcDone(ADC_errCode_t status, uint16_t value, uint32_t context)
{
    (void)context;
    APP_adcStatus = status;
    APP_adcValue  = value;
}

void APP_vInit(void)
{
    /* the pot is on PA0 (ADC_CH_0): its port clock must run before GPIO config */
    if (RCC_enuPeriphClkCtrl(RCC_GPIOA, RCC_ENABLE) != RCC_OK)
    {
        APP_vErrorHandler();
    }
    if (RCC_enuPeriphClkCtrl(RCC_DMA2, RCC_ENABLE) != RCC_OK)
    {
        APP_vErrorHandler();
    }
    if (ADC_enuInit() != ADC_OK)
    {
        APP_vErrorHandler();
    }
    if (HADC_enuRead(HADC_VREFINT, APP_vAdcDone, 0U) != HADC_OK)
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