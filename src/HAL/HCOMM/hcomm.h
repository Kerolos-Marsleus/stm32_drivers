#ifndef HCOMM_H
#define HCOMM_H

#include "i2c.h"
#include "spi.h"
#include "uart.h"
#include "dma.h"

typedef enum
{
    HCOMM_OK = 0,
    HCOMM_NULLPTR,
    HCOMM_INVALID_PROTOCOL,
    HCOMM_INVALID_LEN,
    HCOMM_BUSY,
    HCOMM_NOT_SUPPORTED,
    HCOMM_DRIVER_ERROR,
    HCOMM_ERROR_COUNT
} HCOMM_errCode_t;

typedef enum
{
    HCOMM_PROTOCOL_UART = 0,
    HCOMM_PROTOCOL_SPI,
    HCOMM_PROTOCOL_I2C,
    HCOMM_PROTOCOL_COUNT
} HCOMM_protocol_t;

typedef enum
{
    HCOMM_EVENT_TX_DONE = 0,
    HCOMM_EVENT_RX_DONE,
    HCOMM_EVENT_TRANSFER_DONE,
    HCOMM_EVENT_COUNT
} HCOMM_event_t;

typedef enum
{
    HCOMM_MODE_INTERRUPT = 0,
    HCOMM_MODE_DMA,
    HCOMM_MODE_COUNT
} HCOMM_mode_t;

typedef struct
{
    HCOMM_protocol_t protocol;
    union
    {
        UART_cfg_t uartCfg;
        SPI_cfg_t  spiCfg;
        I2C_cfg_t  i2cCfg;
    } device;
    uint8_t i2cAddr;
    HCOMM_mode_t mode;
    DMA_streamCfg_t txDma;
    DMA_streamCfg_t rxDma;
} HCOMM_cfg_t;

typedef struct HCOMM_inst_s HCOMM_inst_t;

typedef void (*HCOMM_cbf_t)(HCOMM_event_t event, HCOMM_errCode_t status, HCOMM_inst_t *inst);

typedef HCOMM_errCode_t (*HCOMM_sendFn_t)(HCOMM_inst_t *self, const uint8_t *buf, uint16_t len);
typedef HCOMM_errCode_t (*HCOMM_recvFn_t)(HCOMM_inst_t *self, uint8_t *buf, uint16_t len);
typedef HCOMM_errCode_t (*HCOMM_transferFn_t)(HCOMM_inst_t *self, const uint8_t *txBuf,
                                              uint8_t *rxBuf, uint16_t len);

struct HCOMM_inst_s
{
    HCOMM_sendFn_t     send;
    HCOMM_recvFn_t     recv;
    HCOMM_transferFn_t transfer;

    HCOMM_cfg_t      cfg;
    HCOMM_cbf_t      cbf;
    volatile uint8_t txBusy;
    volatile uint8_t rxBusy;
};

HCOMM_errCode_t HCOMM_enuCreateInst(const HCOMM_cfg_t *cfg, HCOMM_inst_t *inst);
HCOMM_errCode_t HCOMM_enuSetCbf(HCOMM_inst_t *self, HCOMM_cbf_t cbf);
HCOMM_errCode_t HCOMM_enuSend(HCOMM_inst_t *self, const uint8_t *buf, uint16_t len);
HCOMM_errCode_t HCOMM_enuRecv(HCOMM_inst_t *self, uint8_t *buf, uint16_t len);
HCOMM_errCode_t HCOMM_enuTransfer(HCOMM_inst_t *self, const uint8_t *txBuf, uint8_t *rxBuf,
                                  uint16_t len);    

#endif /* HCOMM_H */