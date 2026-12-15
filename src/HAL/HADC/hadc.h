#ifndef HADC_H
#define HADC_H

#include "adc.h"
#include "dma.h"
#include "hadc_cfg.h"
#include <stdint.h>

typedef enum
{
    HADC_MODE_INTERRUPT = 0,
    HADC_MODE_DMA,
    HADC_MODE_COUNT
} HADC_mode_t;

typedef struct
{
    ADC_id_t        adc;
    HADC_mode_t     mode;
    DMA_streamCfg_t dma;
} HADC_cfg_t;

typedef enum
{
    HADC_OK = 0,
    HADC_NULLPTR,
    HADC_INVALID_ID,
    HADC_INVALID_CFG,
    HADC_BUSY,
    HADC_ADC_ERROR,
    HADC_DMA_ERROR,
    HADC_OVERRUN,
    HADC_ERROR_COUNT
} HADC_errCode_t;

typedef void (*HADC_cbf_t)(HADC_errCode_t status, uint16_t value, uint32_t context);

HADC_errCode_t HADC_enuInit(void);
HADC_errCode_t HADC_enuRead(HADC_id_t id, HADC_cbf_t cbf, uint32_t context);

#endif /* HADC_H */