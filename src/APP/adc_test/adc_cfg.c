#include "adc_cfg.h"
#include "adc.h"


const ADC_globalCfg_t ADC_globalCfg = {
    .prescaler = ADC_PRESCALER_DIV2,
    .resolution = ADC_RES_12BIT,    
};


const ADC_cfg_t ADC_cfg[ADC_COUNT] = {
    [ADC_POT] = {
        .channel = ADC_CH_0,
        .sampleTime = ADC_SAMPLE_28CYC,
    },
    [ADC_VREFINT] = {
        .channel = ADC_CH_VREFINT,
        .sampleTime = ADC_SAMPLE_84CYC
    }
};
