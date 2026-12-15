#include "hadc.h"
#include "hadc_cfg.h"
#include <stddef.h>

extern const HADC_cfg_t HADC_cfg[HADC_COUNT];

static volatile uint8_t  HADC_u8Busy = 0U;
static volatile uint16_t HADC_u16Sample = 0U;
static HADC_cbf_t        HADC_cbf = NULL;
static uint32_t          HADC_u32Context = 0U;

static void HADC_vAdcDone(ADC_errCode_t status, uint16_t value, uint32_t context);
static void HADC_vDmaDone(DMA_errCode_t status, uint32_t context);

HADC_errCode_t HADC_enuInit(void)
{
    HADC_errCode_t error = HADC_OK;

    for (HADC_id_t id = 0U; (id < HADC_COUNT) && (error == HADC_OK); ++id)
    {
        if ((HADC_cfg[id].mode >= HADC_MODE_COUNT) ||
            ((uint32_t)HADC_cfg[id].adc >= ADC_COUNT))
        {
            error = HADC_INVALID_CFG;
        }
        else if (HADC_cfg[id].mode == HADC_MODE_DMA)
        {
            const DMA_cfg_t dmaCfg = {
                .channel    = HADC_cfg[id].dma.channel,
                .direction  = DMA_DIR_PERIPH_TO_MEM,
                .priority   = HADC_cfg[id].dma.priority,
                .memSize    = DMA_SIZE_HALF_WORD,
                .periphSize = DMA_SIZE_HALF_WORD,
                .memInc     = DMA_DISABLE,
                .periphInc  = DMA_DISABLE,
                .circular   = DMA_DISABLE,
            };

            if (DMA_enuConfigure(HADC_cfg[id].dma.controller, HADC_cfg[id].dma.stream,
                                 &dmaCfg) != DMA_OK)
            {
                error = HADC_DMA_ERROR;
            }
            else if (DMA_enuSetCallback(HADC_cfg[id].dma.controller, HADC_cfg[id].dma.stream,
                                        HADC_vDmaDone, (uint32_t)id) != DMA_OK)
            {
                error = HADC_DMA_ERROR;
            }
            else
            {
                /* configured */
            }
        }
        else
        {
            /* INTERRUPT mode: nothing to do here */
        }
    }
    return error;
}

HADC_errCode_t HADC_enuRead(HADC_id_t id, HADC_cbf_t cbf, uint32_t context)
{
    HADC_errCode_t error = HADC_OK;

    if ((uint32_t)id >= HADC_COUNT)
    {
        error = HADC_INVALID_ID;
    }
    else if (cbf == NULL)
    {
        error = HADC_NULLPTR;
    }
    else if (HADC_u8Busy != 0U)
    {
        error = HADC_BUSY;
    }
    else
    {
        HADC_cbf        = cbf;
        HADC_u32Context = context;
        HADC_u8Busy     = 1U;

        if (HADC_cfg[id].mode == HADC_MODE_INTERRUPT)
        {
            if (ADC_enuStartConvAsync(HADC_cfg[id].adc, HADC_vAdcDone, (uint32_t)id) != ADC_OK)
            {
                error = HADC_ADC_ERROR;
            }
        }
        else
        {
            uint32_t dr;

            if (ADC_enuGetDataRegAddr(&dr) != ADC_OK)
            {
                error = HADC_ADC_ERROR;
            }
            else if (DMA_enuStart(HADC_cfg[id].dma.controller, HADC_cfg[id].dma.stream, dr,
                                  (uint32_t)&HADC_u16Sample, 1U) != DMA_OK)
            {
                error = HADC_DMA_ERROR;
            }
            else if (ADC_enuStartConvDma(HADC_cfg[id].adc) != ADC_OK)
            {
                error = HADC_ADC_ERROR;
                (void)DMA_enuStop(HADC_cfg[id].dma.controller, HADC_cfg[id].dma.stream);
            }
            else
            {
                /* started */
            }
        }

        if (error != HADC_OK)
        {
            HADC_u8Busy = 0U;
        }
    }
    return error;
}

static void HADC_vAdcDone(ADC_errCode_t status, uint16_t value, uint32_t context)
{
    (void)context;
    HADC_u8Busy = 0U;
    HADC_cbf((status == ADC_OK) ? HADC_OK : HADC_OVERRUN, value, HADC_u32Context);
}

static void HADC_vDmaDone(DMA_errCode_t status, uint32_t context)
{
    (void)context;
    HADC_u8Busy = 0U;
    HADC_cbf((status == DMA_OK) ? HADC_OK : HADC_DMA_ERROR, HADC_u16Sample, HADC_u32Context);
}