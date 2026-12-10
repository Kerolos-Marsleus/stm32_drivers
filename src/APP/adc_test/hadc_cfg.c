#include "hadc_cfg.h"
#include "hadc.h"

const HADC_cfg_t HADC_cfg[HADC_COUNT] = {
    [HADC_POT] =
        {
            .adc  = ADC_POT,
            .mode = HADC_MODE_INTERRUPT,
            .dma =
                {
                    .controller = DMA_2,
                    .stream     = DMA_STREAM_0,
                    .channel    = DMA_CHANNEL_0,
                    .priority   = DMA_PRIORITY_HIGH,
                },
        },
    [HADC_VREFINT] =
        {
            .adc  = ADC_VREFINT,
            .mode = HADC_MODE_INTERRUPT,
            .dma =
                {
                    .controller = DMA_2,
                    .stream     = DMA_STREAM_4,
                    .channel    = DMA_CHANNEL_0,
                    .priority   = DMA_PRIORITY_MEDIUM,
                },
        },
};