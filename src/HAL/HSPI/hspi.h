#ifndef HSPI_H
#define HSPI_H

#include "dma.h"
#include "hspi_cfg.h"
#include "spi.h"
#include <stdint.h>

typedef enum
{
    HSPI_MODE_INTERRUPT = 0,
    HSPI_MODE_DMA,
    HSPI_MODE_COUNT
} HSPI_mode_t;

typedef struct
{
    SPI_id_t        spi;
    HSPI_mode_t     mode;
    DMA_streamCfg_t rxDma;
    DMA_streamCfg_t txDma;
} HSPI_cfg_t;

typedef enum
{
    HSPI_OK = 0,
    HSPI_NULLPTR,
    HSPI_INVALID_ID,
    HSPI_INVALID_LEN,
    HSPI_INVALID_CFG,
    HSPI_BUSY,
    HSPI_SPI_ERROR,
    HSPI_DMA_ERROR,
    HSPI_ERROR_COUNT
} HSPI_errCode_t;

/* called from interrupt context when a transfer ends (status = HSPI_OK or an error) */
typedef void (*HSPI_cbf_t)(HSPI_errCode_t status);

HSPI_errCode_t HSPI_enuInit(void);

HSPI_errCode_t HSPI_enuTransfer(HSPI_id_t id, const uint8_t *txBuf, uint8_t *rxBuf, uint16_t len,
                                HSPI_cbf_t cbf);

#endif /* HSPI_H */