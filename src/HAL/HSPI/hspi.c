#include "hspi.h"
#include <stddef.h>

extern const HSPI_cfg_t HSPI_cfg[HSPI_COUNT];
static HSPI_cbf_t       HSPI_cbf[HSPI_COUNT];
static volatile uint8_t HSPI_u8Busy[HSPI_COUNT];
static const uint8_t    HSPI_u8TxDummy = 0xFFU;
static uint8_t          HSPI_u8RxDummy = 0xFFU;

static void HSPI_vSpiDone(SPI_errCode_t status, uint32_t context);
static void HSPI_vRxDmaDone(DMA_errCode_t status, uint32_t context);

HSPI_errCode_t HSPI_enuInit(void)
{
    HSPI_errCode_t error = HSPI_OK;

    for (HSPI_id_t id = 0U; (id < HSPI_COUNT) && (error == HSPI_OK); ++id)
    {
        if (HSPI_cfg[id].mode >= HSPI_MODE_COUNT)
        {
            error = HSPI_INVALID_CFG;
        }
        else if (HSPI_cfg[id].mode == HSPI_MODE_DMA)
        {
            const DMA_cfg_t rxDmaCfg = {
                .channel    = HSPI_cfg[id].rxDma.channel,
                .direction  = DMA_DIR_PERIPH_TO_MEM,
                .priority   = HSPI_cfg[id].rxDma.priority,
                .memSize    = DMA_SIZE_BYTE,
                .periphSize = DMA_SIZE_BYTE,
                .memInc     = DMA_ENABLE,
                .periphInc  = DMA_DISABLE,
                .circular   = DMA_DISABLE,
            };

            const DMA_cfg_t txDmaCfg = {
                .channel    = HSPI_cfg[id].txDma.channel,
                .direction  = DMA_DIR_MEM_TO_PERIPH,
                .priority   = HSPI_cfg[id].txDma.priority,
                .memSize    = DMA_SIZE_BYTE,
                .periphSize = DMA_SIZE_BYTE,
                .memInc     = DMA_ENABLE,
                .periphInc  = DMA_DISABLE,
                .circular   = DMA_DISABLE,
            };

            if (DMA_enuConfigure(HSPI_cfg[id].rxDma.controller, HSPI_cfg[id].rxDma.stream,
                                 &rxDmaCfg) != DMA_OK)
            {
                error = HSPI_DMA_ERROR;
            }
            else if (DMA_enuConfigure(HSPI_cfg[id].txDma.controller, HSPI_cfg[id].txDma.stream,
                                      &txDmaCfg) != DMA_OK)
            {
                error = HSPI_DMA_ERROR;
            }
            else if (DMA_enuSetCallback(HSPI_cfg[id].rxDma.controller, HSPI_cfg[id].rxDma.stream,
                                        HSPI_vRxDmaDone, (uint32_t)id) != DMA_OK)
            {
                error = HSPI_DMA_ERROR;
            }
            else if (SPI_enuSetDma(HSPI_cfg[id].spi, SPI_DMA_TX_RX) != SPI_OK)
            {
                error = HSPI_SPI_ERROR;
            }
            else
            {
                /* configured */
            }
        }
        else
        {
            /* INTERRUPT mode nothing to do here */
        }
    }
    return error;
}

static void HSPI_vRxDmaDone(DMA_errCode_t status, uint32_t context)
{
    HSPI_id_t      id     = (HSPI_id_t)context;
    HSPI_errCode_t result = HSPI_OK;

    if ((uint32_t)id < HSPI_COUNT)
    {
        if (status != DMA_OK)
        {
            /* RX is stopped by HW on error; TX may still be running */
            (void)DMA_enuStop(HSPI_cfg[id].txDma.controller, HSPI_cfg[id].txDma.stream);
            result = HSPI_DMA_ERROR;
        }

        HSPI_u8Busy[id] = 0U;
        if (HSPI_cbf[id] != NULL)
        {
            HSPI_cbf[id](result);
        }
    }
}

HSPI_errCode_t HSPI_enuTransfer(HSPI_id_t id, const uint8_t *txBuf, uint8_t *rxBuf, uint16_t len,
                                HSPI_cbf_t cbf)
{
    HSPI_errCode_t error = HSPI_OK;

    if (id >= HSPI_COUNT)
    {
        error = HSPI_INVALID_ID;
    }
    else if ((txBuf == NULL) && (rxBuf == NULL))
    {
        error = HSPI_NULLPTR;
    }
    else if (len == 0U)
    {
        error = HSPI_INVALID_LEN;
    }
    else if (HSPI_u8Busy[id] != 0U)
    {
        error = HSPI_BUSY;
    }
    else
    {
        HSPI_cbf[id]    = cbf;
        HSPI_u8Busy[id] = 1U;

        if (HSPI_cfg[id].mode == HSPI_MODE_INTERRUPT)
        {
            if (SPI_enuTransferAsync(HSPI_cfg[id].spi, txBuf, rxBuf, len, HSPI_vSpiDone,
                                     (uint32_t)id) != SPI_OK)
            {
                error = HSPI_SPI_ERROR;
            }
        }
        else
        {
            uint32_t    txAddr;
            uint32_t    rxAddr;
            DMA_state_t txInc;

            if (txBuf == NULL)
            {
                txAddr = (uint32_t)&HSPI_u8TxDummy;
                txInc  = DMA_DISABLE;
            }
            else
            {
                txAddr = (uint32_t)txBuf;
                txInc  = DMA_ENABLE;
            }

            if (DMA_enuSetMemInc(HSPI_cfg[id].txDma.controller, HSPI_cfg[id].txDma.stream, txInc) !=
                DMA_OK)
            {
                error = HSPI_DMA_ERROR;
            }

            if (error == HSPI_OK)
            {

                DMA_state_t rxInc;

                if (rxBuf == NULL)
                {
                    rxAddr = (uint32_t)&HSPI_u8RxDummy;
                    rxInc  = DMA_DISABLE;
                }
                else
                {
                    rxAddr = (uint32_t)rxBuf;
                    rxInc  = DMA_ENABLE;
                }

                if (DMA_enuSetMemInc(HSPI_cfg[id].rxDma.controller, HSPI_cfg[id].rxDma.stream,
                                     rxInc) != DMA_OK)
                {
                    error = HSPI_DMA_ERROR;
                }
            }
            if (error == HSPI_OK)
            {
                uint32_t dr;

                if (SPI_enuGetDataRegAddr(HSPI_cfg[id].spi, &dr) != SPI_OK)
                {
                    error = HSPI_SPI_ERROR;
                }
                else if (DMA_enuStart(HSPI_cfg[id].rxDma.controller, HSPI_cfg[id].rxDma.stream, dr,
                                      rxAddr, len) != DMA_OK)
                {
                    error = HSPI_DMA_ERROR;
                }
                else if (DMA_enuStart(HSPI_cfg[id].txDma.controller, HSPI_cfg[id].txDma.stream,
                                      txAddr, dr, len) != DMA_OK)
                {
                    error = HSPI_DMA_ERROR;
                    (void)DMA_enuStop(HSPI_cfg[id].rxDma.controller, HSPI_cfg[id].rxDma.stream);
                }
                else
                {
                }
            }
        }

        if (error != HSPI_OK)
        {
            HSPI_u8Busy[id] = 0U; /* failed to start: release the line */
        }
    }
    return error;
}

static void HSPI_vSpiDone(SPI_errCode_t status, uint32_t context)
{
    HSPI_id_t id = (HSPI_id_t)context;
    if (id < HSPI_COUNT)
    {
        HSPI_u8Busy[id] = 0U;
        if (HSPI_cbf[id] != NULL)
        {
            HSPI_cbf[id]((status == SPI_OK) ? HSPI_OK : HSPI_SPI_ERROR);
        }
    }
}
