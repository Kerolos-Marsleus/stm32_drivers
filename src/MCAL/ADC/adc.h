#ifndef ADC_H
#define ADC_H

#include "adc_cfg.h"
#include <stdint.h>

typedef enum
{
    ADC_PRESCALER_DIV2 = 0U,
    ADC_PRESCALER_DIV4,
    ADC_PRESCALER_DIV6,
    ADC_PRESCALER_DIV8,
    ADC_PRESCALER_COUNT
} ADC_prescaler_t;

typedef enum
{
    ADC_RES_12BIT = 0U,
    ADC_RES_10BIT,
    ADC_RES_8BIT,
    ADC_RES_6BIT,
    ADC_RES_COUNT
} ADC_resolution_t;

typedef enum
{
    ADC_SAMPLE_3CYC = 0U,
    ADC_SAMPLE_15CYC,
    ADC_SAMPLE_28CYC,
    ADC_SAMPLE_56CYC,
    ADC_SAMPLE_84CYC,
    ADC_SAMPLE_112CYC,
    ADC_SAMPLE_144CYC,
    ADC_SAMPLE_480CYC,
    ADC_SAMPLE_COUNT
} ADC_sampleTime_t;

typedef enum
{
    ADC_CH_0 = 0U, /* PA0 */
    ADC_CH_1,      /* PA1 */
    ADC_CH_2,      /* PA2 */
    ADC_CH_3,      /* PA3 */
    ADC_CH_4,      /* PA4 */
    ADC_CH_5,      /* PA5 */
    ADC_CH_6,      /* PA6 */
    ADC_CH_7,      /* PA7 */
    ADC_CH_8,      /* PB0 */
    ADC_CH_9,      /* PB1 */
    ADC_CH_VREFINT = 17U,
    ADC_CH_TEMP    = 18U,
    ADC_CH_MAX
} ADC_channel_t;

typedef enum
{
    ADC_OK = 0U,
    ADC_NULLPTR,
    ADC_INVALID_ID,
    ADC_INVALID_CFG,
    ADC_RCC_ERROR,
    ADC_GPIO_ERROR,
    ADC_NVIC_ERROR,
    ADC_BUSY,
    ADC_OVERRUN,
    ADC_ERROR_COUNT
} ADC_errCode_t;

typedef struct
{
    ADC_prescaler_t  prescaler;
    ADC_resolution_t resolution;
} ADC_globalCfg_t;

typedef struct
{
    ADC_channel_t    channel;
    ADC_sampleTime_t sampleTime;
} ADC_cfg_t;

typedef void (*ADC_cbf_t)(ADC_errCode_t status, uint16_t value, uint32_t context);

ADC_errCode_t ADC_enuInit(void);
ADC_errCode_t ADC_enuStartConvAsync(ADC_id_t id, ADC_cbf_t cbf, uint32_t context);
ADC_errCode_t ADC_enuGetDataRegAddr(uint32_t *addr);
ADC_errCode_t ADC_enuStartConvDma(ADC_id_t id);
#endif /* ADC_H */