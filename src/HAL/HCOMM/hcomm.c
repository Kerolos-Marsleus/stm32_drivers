#include "hcomm.h"
#include "uart.h"
#include <stddef.h>

static const uint8_t HCOMM_spiTxDummy = 0xFFU;
static uint8_t       HCOMM_spiRxDummy;

static void HCOMM_vUartTxDone(UART_errCode_t status, uint32_t context);
static void HCOMM_vUartRxDone(UART_errCode_t status, uint32_t context);

static void HCOMM_vUartTxDmaDone(DMA_errCode_t status, uint32_t context);
static void HCOMM_vUartRxDmaDone(DMA_errCode_t status, uint32_t context);

static void HCOMM_vSpiTxDone(SPI_errCode_t status, uint32_t context);
static void HCOMM_vSpiRxDone(SPI_errCode_t status, uint32_t context);
static void HCOMM_vSpiTransferDone(SPI_errCode_t status, uint32_t context);

static void HCOMM_vSpiTxDmaDone(DMA_errCode_t status, uint32_t context);
static void HCOMM_vSpiRxDmaDone(DMA_errCode_t status, uint32_t context);

static void HCOMM_vI2cTxDone(I2C_errCode_t status, uint32_t context);
static void HCOMM_vI2cRxDone(I2C_errCode_t status, uint32_t context);

static void HCOMM_vI2cWriteDone(I2C_errCode_t status, uint32_t context);
static void HCOMM_vI2cReadDone(I2C_errCode_t status, uint32_t context);

static HCOMM_errCode_t HCOMM_enuUartSend(HCOMM_inst_t *self, const uint8_t *buf, uint16_t len)
{
    HCOMM_errCode_t error = HCOMM_OK;
    if (self->txBusy != 0U)
    {
        error = HCOMM_BUSY;
    }
    else
    {
        self->txBusy = 1U;
        if (UART_enuSendBufAsyncCh(self->cfg.device.uartCfg.channel, buf, len, HCOMM_vUartTxDone,
                                   (uint32_t)self) != UART_OK)
        {
            error        = HCOMM_DRIVER_ERROR;
            self->txBusy = 0U;
        }
    }
    return error;
}

static HCOMM_errCode_t HCOMM_enuUartRecv(HCOMM_inst_t *self, uint8_t *buf, uint16_t len)
{
    HCOMM_errCode_t error = HCOMM_OK;

    if (self->rxBusy != 0U)
    {
        error = HCOMM_BUSY;
    }
    else
    {
        self->rxBusy = 1U;
        if (UART_enuRecvBufAsyncCh(self->cfg.device.uartCfg.channel, buf, len, HCOMM_vUartRxDone,
                                   (uint32_t)self) != UART_OK)
        {
            error        = HCOMM_DRIVER_ERROR;
            self->rxBusy = 0U;
        }
    }

    return error;
}

static HCOMM_errCode_t HCOMM_enuUartSendDma(HCOMM_inst_t *self, const uint8_t *buf, uint16_t len)
{
    HCOMM_errCode_t error = HCOMM_OK;
    uint32_t        dr    = 0U;

    if (self->txBusy != 0U)
    {
        error = HCOMM_BUSY;
    }
    else
    {
        self->txBusy = 1U;
        if ((UART_enuGetDataRegAddrCh(self->cfg.device.uartCfg.channel, &dr) != UART_OK) ||
            (DMA_enuStart(self->cfg.txDma.controller, self->cfg.txDma.stream, (uint32_t)buf, dr,
                          len) != DMA_OK) ||
            (UART_enuDmaCtrlCh(self->cfg.device.uartCfg.channel, UART_DMA_TX, 1U) != UART_OK))
        {
            (void)DMA_enuStop(self->cfg.txDma.controller, self->cfg.txDma.stream);
            error        = HCOMM_DRIVER_ERROR;
            self->txBusy = 0U;
        }
    }
    return error;
}

static HCOMM_errCode_t HCOMM_enuUartRecvDma(HCOMM_inst_t *self, uint8_t *buf, uint16_t len)
{
    HCOMM_errCode_t error = HCOMM_OK;
    uint32_t        dr    = 0U;

    if (self->rxBusy != 0U)
    {
        error = HCOMM_BUSY;
    }
    else
    {
        self->rxBusy = 1U;
        if ((UART_enuGetDataRegAddrCh(self->cfg.device.uartCfg.channel, &dr) != UART_OK) ||
            (DMA_enuStart(self->cfg.rxDma.controller, self->cfg.rxDma.stream, dr, (uint32_t)buf,
                          len) != DMA_OK) ||
            (UART_enuDmaCtrlCh(self->cfg.device.uartCfg.channel, UART_DMA_RX, 1U) != UART_OK))
        {
            (void)DMA_enuStop(self->cfg.rxDma.controller, self->cfg.rxDma.stream);
            error        = HCOMM_DRIVER_ERROR;
            self->rxBusy = 0U;
        }
    }

    return error;
}

static HCOMM_errCode_t HCOMM_enuSpiStart(HCOMM_inst_t *self, const uint8_t *txBuf, uint8_t *rxBuf,
                                         uint16_t len, SPI_cbf_t done)
{
    HCOMM_errCode_t error = HCOMM_OK;

    if ((self->txBusy != 0U) || (self->rxBusy != 0U))
    {
        error = HCOMM_BUSY;
    }
    else
    {
        self->txBusy = 1U;
        self->rxBusy = 1U;
        if (SPI_enuTransferAsyncCh(self->cfg.device.spiCfg.channel, txBuf, rxBuf, len, done,
                                   (uint32_t)self) != SPI_OK)
        {
            error        = HCOMM_DRIVER_ERROR;
            self->txBusy = 0U;
            self->rxBusy = 0U;
        }
    }

    return error;
}

static HCOMM_errCode_t HCOMM_enuSpiSend(HCOMM_inst_t *self, const uint8_t *buf, uint16_t len)
{
    return HCOMM_enuSpiStart(self, buf, NULL, len, HCOMM_vSpiTxDone);
}

static HCOMM_errCode_t HCOMM_enuSpiRecv(HCOMM_inst_t *self, uint8_t *buf, uint16_t len)
{
    return HCOMM_enuSpiStart(self, NULL, buf, len, HCOMM_vSpiRxDone);
}

static HCOMM_errCode_t HCOMM_enuSpiTransfer(HCOMM_inst_t *self, const uint8_t *txBuf,
                                            uint8_t *rxBuf, uint16_t len)
{
    return HCOMM_enuSpiStart(self, txBuf, rxBuf, len, HCOMM_vSpiTransferDone);
}

static HCOMM_errCode_t HCOMM_enuI2cSend(HCOMM_inst_t *self, const uint8_t *buf, uint16_t len)
{
    HCOMM_errCode_t error = HCOMM_OK;

    if ((self->txBusy != 0U) || (self->rxBusy != 0U))
    {
        error = HCOMM_BUSY;
    }
    else
    {
        self->txBusy = 1U;
        if (I2C_enuSendAsyncCh(self->cfg.device.i2cCfg.channel, self->cfg.i2cAddr, buf, len,
                               I2C_STOP, HCOMM_vI2cTxDone, (uint32_t)self) != I2C_OK)
        {
            error        = HCOMM_DRIVER_ERROR;
            self->txBusy = 0U;
        }
    }

    return error;
}

static HCOMM_errCode_t HCOMM_enuI2cRecv(HCOMM_inst_t *self, uint8_t *buf, uint16_t len)
{
    HCOMM_errCode_t error = HCOMM_OK;

    if ((self->txBusy != 0U) || (self->rxBusy != 0U))
    {
        error = HCOMM_BUSY;
    }
    else
    {
        self->rxBusy = 1U;
        if (I2C_enuReceiveAsyncCh(self->cfg.device.i2cCfg.channel, self->cfg.i2cAddr, buf, len,
                                  I2C_STOP, HCOMM_vI2cRxDone, (uint32_t)self) != I2C_OK)
        {
            error        = HCOMM_DRIVER_ERROR;
            self->rxBusy = 0U;
        }
    }

    return error;
}

static HCOMM_errCode_t HCOMM_enuI2cWriteRead(HCOMM_inst_t *self, const uint8_t *txBuf,
                                             uint16_t txLen, uint8_t *rxBuf, uint16_t rxLen)
{
    HCOMM_errCode_t error = HCOMM_OK;

    if ((self->txBusy != 0U) || (self->rxBusy != 0U))
    {
        error = HCOMM_BUSY;
    }
    else
    {
        self->txBusy = 1U;
        self->rxBusy = 1U;
        self->rxBuf  = rxBuf;
        self->rxLen  = rxLen;
        if (I2C_enuSendAsyncCh(self->cfg.device.i2cCfg.channel, self->cfg.i2cAddr, txBuf, txLen,
                               I2C_NO_STOP, HCOMM_vI2cWriteDone, (uint32_t)self) != I2C_OK)
        {
            error        = HCOMM_DRIVER_ERROR;
            self->txBusy = 0U;
            self->rxBusy = 0U;
        }
    }

    return error;
}

static HCOMM_errCode_t HCOMM_enuDmaSetup(const DMA_streamCfg_t *streamCfg,
                                         DMA_direction_t direction, DMA_cbf_t cbf,
                                         HCOMM_inst_t *self)
{
    HCOMM_errCode_t error  = HCOMM_OK;
    const DMA_cfg_t dmaCfg = {
        .channel    = streamCfg->channel,
        .direction  = direction,
        .priority   = streamCfg->priority,
        .memSize    = DMA_SIZE_BYTE,
        .periphSize = DMA_SIZE_BYTE,
        .memInc     = DMA_ENABLE,
        .periphInc  = DMA_DISABLE,
        .circular   = DMA_DISABLE,
    };

    if ((DMA_enuConfigure(streamCfg->controller, streamCfg->stream, &dmaCfg) != DMA_OK) ||
        (DMA_enuSetCallback(streamCfg->controller, streamCfg->stream, cbf, (uint32_t)self)) !=
            DMA_OK)
    {
        error = HCOMM_DRIVER_ERROR;
    }
    return error;
}

static HCOMM_errCode_t HCOMM_enuUartDmaInit(HCOMM_inst_t *self)
{
    HCOMM_errCode_t error =
        HCOMM_enuDmaSetup(&self->cfg.txDma, DMA_DIR_MEM_TO_PERIPH, HCOMM_vUartTxDmaDone, self);

    if (error == HCOMM_OK)
    {
        error =
            HCOMM_enuDmaSetup(&self->cfg.rxDma, DMA_DIR_PERIPH_TO_MEM, HCOMM_vUartRxDmaDone, self);
    }
    if (error == HCOMM_OK)
    {
        self->sendDma = HCOMM_enuUartSendDma;
        self->recvDma = HCOMM_enuUartRecvDma;
    }
    return error;
}

static HCOMM_errCode_t HCOMM_enuSpiStartDma(HCOMM_inst_t *self, const uint8_t *txBuf,
                                            uint8_t *rxBuf, uint16_t len, HCOMM_event_t event)
{
    HCOMM_errCode_t error = HCOMM_OK;

    if ((self->txBusy != 0U) || (self->rxBusy != 0U))
    {
        error = HCOMM_BUSY;
    }
    else
    {
        const SPI_ch_t         ch    = self->cfg.device.spiCfg.channel;
        uint32_t               dr    = 0U;
        const DMA_streamCfg_t *txDma = &self->cfg.txDma;
        const DMA_streamCfg_t *rxDma = &self->cfg.rxDma;
        uint32_t               txAddr;
        uint32_t               rxAddr;
        DMA_state_t            txInc;
        DMA_state_t            rxInc;

        self->txBusy = 1U;
        self->rxBusy = 1U;
        self->event  = event;

        if (txBuf == NULL)
        {
            txAddr = (uint32_t)&HCOMM_spiTxDummy;
            txInc  = DMA_DISABLE;
        }
        else
        {
            txAddr = (uint32_t)txBuf;
            txInc  = DMA_ENABLE;
        }

        if (rxBuf == NULL)
        {
            rxAddr = (uint32_t)&HCOMM_spiRxDummy;
            rxInc  = DMA_DISABLE;
        }
        else
        {
            rxAddr = (uint32_t)rxBuf;
            rxInc  = DMA_ENABLE;
        }

        if (DMA_enuSetMemInc(txDma->controller, txDma->stream, txInc) != DMA_OK)
        {
            error = HCOMM_DRIVER_ERROR;
        }
        else if (DMA_enuSetMemInc(rxDma->controller, rxDma->stream, rxInc) != DMA_OK)
        {
            error = HCOMM_DRIVER_ERROR;
        }
        else if (SPI_enuGetDataRegAddrCh(ch, &dr) != SPI_OK)
        {
            error = HCOMM_DRIVER_ERROR;
        }
        else if (DMA_enuStart(rxDma->controller, rxDma->stream, dr, rxAddr, len) != DMA_OK)
        {
            error = HCOMM_DRIVER_ERROR;
        }
        else if (DMA_enuStart(txDma->controller, txDma->stream, txAddr, dr, len) != DMA_OK)
        {
            error = HCOMM_DRIVER_ERROR;
        }
        else if (SPI_enuSetDmaCh(ch, SPI_DMA_TX_RX) != SPI_OK)
        {
            error = HCOMM_DRIVER_ERROR;
        }
        else
        {
        }

        if (error != HCOMM_OK)
        {
            (void)DMA_enuStop(txDma->controller, txDma->stream);
            (void)DMA_enuStop(rxDma->controller, rxDma->stream);
            (void)SPI_enuSetDmaCh(ch, SPI_DMA_NONE);
            self->txBusy = 0U;
            self->rxBusy = 0U;
        }
    }
    return error;
}

static HCOMM_errCode_t HCOMM_enuSpiSendDma(HCOMM_inst_t *self, const uint8_t *buf, uint16_t len)
{
    return HCOMM_enuSpiStartDma(self, buf, NULL, len, HCOMM_EVENT_TX_DONE);
}

static HCOMM_errCode_t HCOMM_enuSpiRecvDma(HCOMM_inst_t *self, uint8_t *buf, uint16_t len)
{
    return HCOMM_enuSpiStartDma(self, NULL, buf, len, HCOMM_EVENT_RX_DONE);
}

static HCOMM_errCode_t HCOMM_enuSpiTransferDma(HCOMM_inst_t *self, const uint8_t *txBuf,
                                               uint8_t *rxBuf, uint16_t len)
{
    return HCOMM_enuSpiStartDma(self, txBuf, rxBuf, len, HCOMM_EVENT_TRANSFER_DONE);
}

static HCOMM_errCode_t HCOMM_enuSpiDmaInit(HCOMM_inst_t *self)
{
    HCOMM_errCode_t error =
        HCOMM_enuDmaSetup(&self->cfg.txDma, DMA_DIR_MEM_TO_PERIPH, HCOMM_vSpiTxDmaDone, self);

    if (error == HCOMM_OK)
    {
        error =
            HCOMM_enuDmaSetup(&self->cfg.rxDma, DMA_DIR_PERIPH_TO_MEM, HCOMM_vSpiRxDmaDone, self);
    }
    if (error == HCOMM_OK)
    {
        self->sendDma     = HCOMM_enuSpiSendDma;
        self->recvDma     = HCOMM_enuSpiRecvDma;
        self->transferDma = HCOMM_enuSpiTransferDma;
    }
    return error;
}

HCOMM_errCode_t HCOMM_enuCreateInst(const HCOMM_cfg_t *cfg, HCOMM_inst_t *self)
{
    HCOMM_errCode_t error = HCOMM_OK;

    if ((cfg == NULL) || (self == NULL))
    {
        error = HCOMM_NULLPTR;
    }
    else
    {
        self->send        = NULL;
        self->recv        = NULL;
        self->cbf         = NULL;
        self->transfer    = NULL;
        self->sendDma     = NULL;
        self->recvDma     = NULL;
        self->transferDma = NULL;
        self->writeRead   = NULL;
        self->txBusy      = 0U;
        self->rxBusy      = 0U;

        self->cfg = *cfg;

        switch (cfg->protocol)
        {
        case HCOMM_PROTOCOL_UART:
        {
            if (UART_enuInitCh(&self->cfg.device.uartCfg) != UART_OK)
            {
                error = HCOMM_DRIVER_ERROR;
            }
            else if (self->cfg.dmaEn != 0U)
            {
                error = HCOMM_enuUartDmaInit(self);
            }
            else
            {
                /* interrupt */
            }
            if (error == HCOMM_OK)
            {
                self->send = HCOMM_enuUartSend;
                self->recv = HCOMM_enuUartRecv;
            }
            break;
        }
        case HCOMM_PROTOCOL_SPI:
        {
            if (SPI_enuInitCh(&self->cfg.device.spiCfg) != SPI_OK)
            {
                error = HCOMM_DRIVER_ERROR;
            }
            else if (self->cfg.dmaEn != 0U)
            {
                error = HCOMM_enuSpiDmaInit(self);
            }
            else
            {
                /* interrupt */
            }
            if (error == HCOMM_OK)
            {
                self->send     = HCOMM_enuSpiSend;
                self->recv     = HCOMM_enuSpiRecv;
                self->transfer = HCOMM_enuSpiTransfer;
            }
            break;
        }
        case HCOMM_PROTOCOL_I2C:
        {
            if (I2C_enuInitCh(&self->cfg.device.i2cCfg) != I2C_OK)
            {
                error = HCOMM_DRIVER_ERROR;
            }
            else
            {
                self->send      = HCOMM_enuI2cSend;
                self->recv      = HCOMM_enuI2cRecv;
                self->writeRead = HCOMM_enuI2cWriteRead;
            }
            break;
        }
        default:
            error = HCOMM_INVALID_PROTOCOL;
            break;
        }
    }

    return error;
}

HCOMM_errCode_t HCOMM_enuSetCbf(HCOMM_inst_t *self, HCOMM_cbf_t cbf)
{
    HCOMM_errCode_t error = HCOMM_OK;
    if (self == NULL)
    {
        error = HCOMM_NULLPTR;
    }
    else
    {
        self->cbf = cbf;
    }
    return error;
}

HCOMM_errCode_t HCOMM_enuSend(HCOMM_inst_t *self, const uint8_t *buf, uint16_t len)
{
    HCOMM_errCode_t error = HCOMM_OK;
    if (self == NULL || buf == NULL)
    {
        error = HCOMM_NULLPTR;
    }
    else if (len == 0U)
    {
        error = HCOMM_INVALID_LEN;
    }
    else if (self->send == NULL)
    {
        error = HCOMM_NOT_SUPPORTED;
    }
    else
    {
        error = self->send(self, buf, len);
    }

    return error;
}

HCOMM_errCode_t HCOMM_enuRecv(HCOMM_inst_t *self, uint8_t *buf, uint16_t len)
{
    HCOMM_errCode_t error = HCOMM_OK;

    if ((self == NULL) || (buf == NULL))
    {
        error = HCOMM_NULLPTR;
    }
    else if (len == 0U)
    {
        error = HCOMM_INVALID_LEN;
    }
    else if (self->recv == NULL)
    {
        error = HCOMM_NOT_SUPPORTED;
    }
    else
    {
        error = self->recv(self, buf, len);
    }

    return error;
}

HCOMM_errCode_t HCOMM_enuTransfer(HCOMM_inst_t *self, const uint8_t *txBuf, uint8_t *rxBuf,
                                  uint16_t len)
{
    HCOMM_errCode_t error = HCOMM_OK;

    if ((self == NULL) || ((txBuf == NULL) && (rxBuf == NULL)))
    {
        error = HCOMM_NULLPTR;
    }
    else if (len == 0U)
    {
        error = HCOMM_INVALID_LEN;
    }
    else if (self->transfer == NULL)
    {
        error = HCOMM_NOT_SUPPORTED;
    }
    else
    {
        error = self->transfer(self, txBuf, rxBuf, len);
    }
    return error;
}
HCOMM_errCode_t HCOMM_enuSendDma(HCOMM_inst_t *self, const uint8_t *buf, uint16_t len)
{
    HCOMM_errCode_t error = HCOMM_OK;

    if ((self == NULL) || (buf == NULL))
    {
        error = HCOMM_NULLPTR;
    }
    else if (len == 0U)
    {
        error = HCOMM_INVALID_LEN;
    }
    else if (self->sendDma == NULL)
    {
        error = HCOMM_NOT_SUPPORTED;
    }
    else
    {
        error = self->sendDma(self, buf, len);
    }

    return error;
}

HCOMM_errCode_t HCOMM_enuRecvDma(HCOMM_inst_t *self, uint8_t *buf, uint16_t len)
{
    HCOMM_errCode_t error = HCOMM_OK;

    if ((self == NULL) || (buf == NULL))
    {
        error = HCOMM_NULLPTR;
    }
    else if (len == 0U)
    {
        error = HCOMM_INVALID_LEN;
    }
    else if (self->recvDma == NULL)
    {
        error = HCOMM_NOT_SUPPORTED;
    }
    else
    {
        error = self->recvDma(self, buf, len);
    }

    return error;
}

HCOMM_errCode_t HCOMM_enuTransferDma(HCOMM_inst_t *self, const uint8_t *txBuf, uint8_t *rxBuf,
                                     uint16_t len)
{
    HCOMM_errCode_t error = HCOMM_OK;

    if ((self == NULL) || ((txBuf == NULL) && (rxBuf == NULL)))
    {
        error = HCOMM_NULLPTR;
    }
    else if (len == 0U)
    {
        error = HCOMM_INVALID_LEN;
    }
    else if (self->transferDma == NULL)
    {
        error = HCOMM_NOT_SUPPORTED;
    }
    else
    {
        error = self->transferDma(self, txBuf, rxBuf, len);
    }

    return error;
}

HCOMM_errCode_t HCOMM_enuWriteRead(HCOMM_inst_t *self, const uint8_t *txBuf, uint16_t txLen,
                                   uint8_t *rxBuf, uint16_t rxLen)
{
    HCOMM_errCode_t error = HCOMM_OK;

    if ((self == NULL) || (txBuf == NULL) || (rxBuf == NULL))
    {
        error = HCOMM_NULLPTR;
    }
    else if ((txLen == 0U) || (rxLen == 0U))
    {
        error = HCOMM_INVALID_LEN;
    }
    else if (self->writeRead == NULL)
    {
        error = HCOMM_NOT_SUPPORTED;
    }
    else
    {
        error = self->writeRead(self, txBuf, txLen, rxBuf, rxLen);
    }
    return error;
}

static void HCOMM_vUartTxDone(UART_errCode_t status, uint32_t context)
{
    HCOMM_inst_t   *self   = (HCOMM_inst_t *)context;
    HCOMM_errCode_t result = (status == UART_OK) ? HCOMM_OK : HCOMM_DRIVER_ERROR;
    self->txBusy           = 0U;
    if (self->cbf != NULL)
    {
        self->cbf(HCOMM_EVENT_TX_DONE, result, self);
    }
}

static void HCOMM_vUartRxDone(UART_errCode_t status, uint32_t context)
{
    HCOMM_inst_t   *self   = (HCOMM_inst_t *)context;
    HCOMM_errCode_t result = (status == UART_OK) ? HCOMM_OK : HCOMM_DRIVER_ERROR;

    self->rxBusy = 0U;
    if (self->cbf != NULL)
    {
        self->cbf(HCOMM_EVENT_RX_DONE, result, self);
    }
}

static void HCOMM_vSpiFinish(SPI_errCode_t status, uint32_t context, HCOMM_event_t event)
{
    HCOMM_inst_t   *self   = (HCOMM_inst_t *)context;
    HCOMM_errCode_t result = (status == SPI_OK) ? HCOMM_OK : HCOMM_DRIVER_ERROR;

    self->rxBusy = 0U;
    self->txBusy = 0U;

    if (self->cbf != NULL)
    {
        self->cbf(event, result, self);
    }
}

static void HCOMM_vSpiTxDone(SPI_errCode_t status, uint32_t context)
{
    HCOMM_vSpiFinish(status, context, HCOMM_EVENT_TX_DONE);
}

static void HCOMM_vSpiRxDone(SPI_errCode_t status, uint32_t context)
{
    HCOMM_vSpiFinish(status, context, HCOMM_EVENT_RX_DONE);
}

static void HCOMM_vSpiTransferDone(SPI_errCode_t status, uint32_t context)
{
    HCOMM_vSpiFinish(status, context, HCOMM_EVENT_TRANSFER_DONE);
}

static void HCOMM_vI2cFinish(I2C_errCode_t status, uint32_t context, HCOMM_event_t event)
{
    HCOMM_inst_t   *self   = (HCOMM_inst_t *)context;
    HCOMM_errCode_t result = (status == I2C_OK) ? HCOMM_OK : HCOMM_DRIVER_ERROR;

    self->txBusy = 0U;
    self->rxBusy = 0U;
    if (self->cbf != NULL)
    {
        self->cbf(event, result, self);
    }
}

static void HCOMM_vI2cTxDone(I2C_errCode_t status, uint32_t context)
{
    HCOMM_vI2cFinish(status, context, HCOMM_EVENT_TX_DONE);
}

static void HCOMM_vI2cRxDone(I2C_errCode_t status, uint32_t context)
{
    HCOMM_vI2cFinish(status, context, HCOMM_EVENT_RX_DONE);
}

static void HCOMM_vI2cReadDone(I2C_errCode_t status, uint32_t context)
{
    HCOMM_vI2cFinish(status, context, HCOMM_EVENT_TRANSFER_DONE);
}

static void HCOMM_vI2cWriteDone(I2C_errCode_t status, uint32_t context)
{
    HCOMM_inst_t *self   = (HCOMM_inst_t *)context;
    I2C_errCode_t result = status;

    if (result == I2C_OK)
    {
        result =
            I2C_enuReceiveAsyncCh(self->cfg.device.i2cCfg.channel, self->cfg.i2cAddr, self->rxBuf,
                                  self->rxLen, I2C_STOP, HCOMM_vI2cReadDone, context);
    }
    if (result != I2C_OK)
    {
        HCOMM_vI2cFinish(result, context, HCOMM_EVENT_TRANSFER_DONE);
    }
}

static void HCOMM_vUartTxDmaDone(DMA_errCode_t status, uint32_t context)
{
    HCOMM_inst_t   *self   = (HCOMM_inst_t *)context;
    HCOMM_errCode_t result = (status == DMA_OK) ? HCOMM_OK : HCOMM_DRIVER_ERROR;
    (void)UART_enuDmaCtrlCh(self->cfg.device.uartCfg.channel, UART_DMA_TX, 0U);
    self->txBusy = 0U;
    if (self->cbf != NULL)
    {
        self->cbf(HCOMM_EVENT_TX_DONE, result, self);
    }
}

static void HCOMM_vUartRxDmaDone(DMA_errCode_t status, uint32_t context)
{
    HCOMM_inst_t   *self   = (HCOMM_inst_t *)context;
    HCOMM_errCode_t result = (status == DMA_OK) ? HCOMM_OK : HCOMM_DRIVER_ERROR;
    (void)UART_enuDmaCtrlCh(self->cfg.device.uartCfg.channel, UART_DMA_RX, 0U);
    self->rxBusy = 0U;
    if (self->cbf != NULL)
    {
        self->cbf(HCOMM_EVENT_RX_DONE, result, self);
    }
}

static void HCOMM_vSpiDmaFinish(DMA_errCode_t status, uint32_t context)
{
    HCOMM_inst_t       *self   = (HCOMM_inst_t *)context;
    const HCOMM_event_t event  = self->event;
    HCOMM_errCode_t     result = HCOMM_OK;

    if (status != DMA_OK)
    {
        (void)DMA_enuStop(self->cfg.txDma.controller, self->cfg.txDma.stream);
        (void)DMA_enuStop(self->cfg.rxDma.controller, self->cfg.rxDma.stream);
        result = HCOMM_DRIVER_ERROR;
    }
    (void)SPI_enuSetDmaCh(self->cfg.device.spiCfg.channel, SPI_DMA_NONE);

    self->txBusy = 0U;
    self->rxBusy = 0U;
    if (self->cbf != NULL)
    {
        self->cbf(event, result, self);
    }
}

static void HCOMM_vSpiRxDmaDone(DMA_errCode_t status, uint32_t context)
{
    HCOMM_vSpiDmaFinish(status, context);
}

static void HCOMM_vSpiTxDmaDone(DMA_errCode_t status, uint32_t context)
{
    if (status != DMA_OK)
    {
        HCOMM_vSpiDmaFinish(status, context);
    }
}