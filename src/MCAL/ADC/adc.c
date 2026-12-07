#include "adc.h"
#include "adc_cfg.h"
#include "adc_priv.h"
#include "gpio.h"
#include "rcc.h"

static const GPIO_pinId_t ADC_pin[ADC_CH_9 + 1U] = {
    [ADC_CH_0] = {GPIO_PORTA, GPIO_PIN0}, [ADC_CH_1] = {GPIO_PORTA, GPIO_PIN1},
    [ADC_CH_2] = {GPIO_PORTA, GPIO_PIN2}, [ADC_CH_3] = {GPIO_PORTA, GPIO_PIN3},
    [ADC_CH_4] = {GPIO_PORTA, GPIO_PIN4}, [ADC_CH_5] = {GPIO_PORTA, GPIO_PIN5},
    [ADC_CH_6] = {GPIO_PORTA, GPIO_PIN6}, [ADC_CH_7] = {GPIO_PORTA, GPIO_PIN7},
    [ADC_CH_8] = {GPIO_PORTB, GPIO_PIN0}, [ADC_CH_9] = {GPIO_PORTB, GPIO_PIN1},
};

static ADC_commonReg_t *const ADC_commonBase = (ADC_commonReg_t *)ADC_COMMON_BASE;
static ADC_reg_t *const       ADC_base       = (ADC_reg_t *)ADC_ADC1_BASE;
extern const ADC_globalCfg_t  ADC_globalCfg;
extern const ADC_cfg_t        ADC_cfg[ADC_COUNT];

ADC_errCode_t ADC_enuInit(void)
{
    ADC_errCode_t error = ADC_OK;

    if (RCC_enuPeriphClkCtrl(RCC_ADC1, RCC_ENABLE) != RCC_OK)
    {
        error = ADC_RCC_ERROR;
    }
    else if (((uint32_t)ADC_globalCfg.prescaler >= ADC_PRESCALER_COUNT) ||
             ((uint32_t)ADC_globalCfg.resolution >= ADC_RES_COUNT))
    {
        error = ADC_INVALID_CFG;
    }
    else
    {
        uint32_t ccr = ADC_commonBase->CCR;
        ccr &= ~ADC_CCR_ADCPRE_MASK;
        ccr |= ((uint32_t)ADC_globalCfg.prescaler << ADC_CCR_ADCPRE_POS);
        ADC_commonBase->CCR = ccr;

        uint32_t cr1 = ADC_base->CR1;
        cr1 &= ~ADC_CR1_RES_MASK;
        cr1 |= ((uint32_t)ADC_globalCfg.resolution << ADC_CR1_RES_POS);
        ADC_base->CR1 = cr1;
    }

    for (ADC_id_t id = 0U; (id < ADC_COUNT) && (error == ADC_OK); ++id)
    {
        const ADC_channel_t ch = ADC_cfg[id].channel;
        if ((ch > ADC_CH_9) && (ch != ADC_CH_VREFINT) && (ch != ADC_CH_TEMP))
        {
            error = ADC_INVALID_CFG;
        }
        else if ((uint32_t)ADC_cfg[id].sampleTime >= ADC_SAMPLE_COUNT)
        {
            error = ADC_INVALID_CFG;
        }
        else
        {

            if ((ch == ADC_CH_VREFINT) || (ch == ADC_CH_TEMP))
            {
                ADC_commonBase->CCR |= ADC_CCR_TSVREFE_MASK;
            }

            if (ch <= ADC_CH_9)
            {
                GPIO_pinCfg_t pinCfg = {
                    .port      = ADC_pin[ch].port,
                    .pin       = ADC_pin[ch].pin,
                    .outType   = GPIO_OUTPUT_PUSH_PULL,
                    .speed     = GPIO_SPEED_LOW,
                    .mode      = GPIO_MODE_ANALOG,
                    .pupd      = GPIO_PUPD_NONE,
                    .af        = GPIO_AF0,
                    .initState = GPIO_PIN_STATE_LOW,
                };

                if (GPIO_enuPinInit(&pinCfg) != GPIO_OK)
                {
                    error = ADC_GPIO_ERROR;
                }
            }
            if (error == ADC_OK)
            {
                volatile uint32_t *smpr;
                uint32_t           pos;

                if (ch < ADC_SMPR1_FIRST_CH)
                {
                    smpr = &ADC_base->SMPR2;
                    pos  = (uint32_t)ch * ADC_SMP_WIDTH;
                }
                else
                {
                    smpr = &ADC_base->SMPR1;
                    pos  = ((uint32_t)ch - ADC_SMPR1_FIRST_CH) * ADC_SMP_WIDTH;
                }

                uint32_t reg = *smpr;
                reg &= ~(ADC_SMP_FIELD_MASK << pos);
                reg |= ((uint32_t)ADC_cfg[id].sampleTime << pos);
                *smpr = reg;
            }
        }
    }
    if (error == ADC_OK)
    {
        uint32_t hclk;

        if (RCC_enuHclkFreqGet(&hclk) != RCC_OK)
        {
            error = ADC_RCC_ERROR;
        }
        else
        {
            ADC_base->CR2 |= ADC_CR2_ADON_MASK;
            const uint32_t loops = ADC_T_STARTUP_US * (hclk / 1000000U);
            for (volatile uint32_t i = 0; i < loops; ++i)
            {
                // wait until adc is init (7eta gad3ana mni)
            }
        }
    }
    return error;
}