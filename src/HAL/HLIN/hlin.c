#include "hlin.h"
#include <stddef.h>

static const uint8_t HLIN_pidTable[HLIN_ID_COUNT] = {
    0x80U, 0xC1U, 0x42U, 0x03U, 0xC4U, 0x85U, 0x06U, 0x47U, 0x08U, 0x49U, 0xCAU, 0x8BU, 0x4CU,
    0x0DU, 0x8EU, 0xCFU, 0x50U, 0x11U, 0x92U, 0xD3U, 0x14U, 0x55U, 0xD6U, 0x97U, 0xD8U, 0x99U,
    0x1AU, 0x5BU, 0x9CU, 0xDDU, 0x5EU, 0x1FU, 0x20U, 0x61U, 0xE2U, 0xA3U, 0x64U, 0x25U, 0xA6U,
    0xE7U, 0xA8U, 0xE9U, 0x6AU, 0x2BU, 0xECU, 0xADU, 0x2EU, 0x6FU, 0xF0U, 0xB1U, 0x32U, 0x73U,
    0xB4U, 0xF5U, 0x76U, 0x37U, 0x78U, 0x39U, 0xBAU, 0xFBU, 0x3CU, 0x7DU, 0xFEU, 0xBFU,
};

static void HLIN_vSendAndListen(HLIN_inst_t *self, HLIN_state_t next, uint8_t byte);
static void HLIN_vStartResponse(HLIN_inst_t *self);

HLIN_errCode_t HLIN_enuGetPid(uint8_t id, uint8_t *pid)
{
    HLIN_errCode_t error = HLIN_OK;
    if (pid == NULL)
    {
        error = HLIN_NULLPTR;
    }
    else if (id >= HLIN_ID_COUNT)
    {
        error = HLIN_INVALID_ID;
    }
    else
    {
        *pid = HLIN_pidTable[id];
    }
    return error;
}

HLIN_errCode_t HLIN_enuCalcChecksum(uint8_t start, const uint8_t *data, uint8_t len,
                                    uint8_t *checksum)
{
    HLIN_errCode_t error = HLIN_OK;
    if ((data == NULL) || (checksum == NULL))
    {
        error = HLIN_NULLPTR;
    }
    else if ((len == 0U) || (len > HLIN_DATA_MAX))
    {
        error = HLIN_INVALID_LEN;
    }
    else
    {
        uint16_t sum = start;
        for (uint8_t i = 0U; i < len; i++)
        {
            sum += data[i];
            if (sum > HLIN_BYTE_MAX)
            {
                sum -= HLIN_BYTE_MAX;
            }
        }
        *checksum = (uint8_t)~sum;
    }
    return error;
}

HLIN_errCode_t HLIN_enuSendHeader(HLIN_inst_t *self, uint8_t id)
{
    HLIN_errCode_t error = HLIN_OK;
    uint8_t        pid   = 0U;
    if (self == NULL)
    {
        error = HLIN_NULLPTR;
    }
    else if (self->state != HLIN_STATE_IDLE)
    {
        error = HLIN_BUSY;
    }
    else if (HLIN_enuGetPid(id, &pid) != HLIN_OK)
    {
        error = HLIN_INVALID_ID;
    }
    else
    {
        self->pid   = pid;
        self->state = HLIN_STATE_TX_BREAK;
        if (UART_enuSendBreakCh(self->cfg.uartCfg.channel) != UART_OK)
        {
            self->state = HLIN_STATE_IDLE;
            error       = HLIN_UART_ERROR;
        }
    }
    return error;
}

static void HLIN_vByteDone(UART_errCode_t status, uint32_t context)
{
    HLIN_inst_t *self = (HLIN_inst_t *)context;
    (void)status;

    if (self->rxByte != self->txByte)
    {
        self->state = HLIN_STATE_IDLE;
    }
    else if (self->state == HLIN_STATE_TX_SYNC)
    {
        HLIN_vSendAndListen(self, HLIN_STATE_TX_PID, self->pid);
    }
    else if (self->state == HLIN_STATE_TX_PID)
    {
        HLIN_vStartResponse(self);
    }
    else if (self->state == HLIN_STATE_TX_DATA)
    {
        self->idx++;
        if (self->idx < self->len)
        {
            HLIN_vSendAndListen(self, HLIN_STATE_TX_DATA, self->buf[self->idx]);
        }
        else
        {
            self->state = HLIN_STATE_IDLE;
        }
    }
    else
    {
        self->state = HLIN_STATE_IDLE;
    }
}

static void HLIN_vSendAndListen(HLIN_inst_t *self, HLIN_state_t next, uint8_t byte)
{
    self->txByte = byte;
    self->state  = next;

    if (UART_enuRecvBufAsyncCh(self->cfg.uartCfg.channel, &self->rxByte, 1U, HLIN_vByteDone,
                               (uint32_t)self) != UART_OK)
    {
        self->state = HLIN_STATE_IDLE;
    }
    else if (UART_enuSendByteCh(self->cfg.uartCfg.channel, byte) != UART_OK)
    {
        self->state = HLIN_STATE_IDLE;
    }
    else
    {
    }
}

static void HLIN_vPublish(HLIN_inst_t *self, const HLIN_frameCfg_t *frame)
{
    uint8_t checkSum = 0U;
    for (uint8_t i = 0U; i < frame->len; ++i)
    {
        self->buf[i] = frame->data[i];
    }
    self->len = frame->len;
    if (frame->checksum == HLIN_CHECKSUM_CLASSIC)
    {
        (void)HLIN_enuCalcChecksum(0U, self->buf, self->len, &checkSum);
    }
    else
    {
        (void)HLIN_enuCalcChecksum(self->pid, self->buf, self->len, &checkSum);
    }
    self->buf[self->len] = checkSum;
    self->len += 1U;
    self->idx = 0U;
    HLIN_vSendAndListen(self, HLIN_STATE_TX_DATA, self->buf[0]);
}

static void HLIN_vStartResponse(HLIN_inst_t *self)
{
    uint8_t id  = self->pid & HLIN_ID_MASK;
    uint8_t row = self->frameIndex[id];

    if (row == HLIN_NOT_MINE)
    {
        self->state = HLIN_STATE_IDLE;
    }
    else if (self->cfg.frames[row].dir == HLIN_DIR_PUBLISH)
    {
        HLIN_vPublish(self, &self->cfg.frames[row]);
    }
    else
    {
        /* recieve the data*/
        self->state = HLIN_STATE_IDLE;
    }
}

static void HLIN_vBreakDone(UART_errCode_t status, uint32_t context)
{
    HLIN_inst_t *self = (HLIN_inst_t *)context;
    (void)status;
    if (self->state == HLIN_STATE_TX_BREAK)
    {
        HLIN_vSendAndListen(self, HLIN_STATE_TX_SYNC, HLIN_SYNC_BYTE);
    }
}

static HLIN_errCode_t HLIN_enuBuildIndex(HLIN_inst_t *self)
{
    HLIN_errCode_t error = HLIN_OK;

    for (uint8_t id = 0U; id < HLIN_ID_COUNT; ++id)
    {
        self->frameIndex[id] = HLIN_NOT_MINE;
    }

    if (self->cfg.frames == NULL)
    {
        error = HLIN_NULLPTR;
    }

    for (uint8_t row = 0U; (row < self->cfg.frameCount) && (error == HLIN_OK); ++row)
    {
        const HLIN_frameCfg_t *frame = &self->cfg.frames[row];
        if (frame->data == NULL)
        {
            error = HLIN_NULLPTR;
        }
        else if (frame->id >= HLIN_ID_COUNT)
        {
            error = HLIN_INVALID_ID;
        }
        else if ((frame->len == 0U) || (frame->len > HLIN_DATA_MAX))
        {
            error = HLIN_INVALID_LEN;
        }
        else if (((uint32_t)frame->dir >= (uint32_t)HLIN_DIR_COUNT) ||
                 ((uint32_t)frame->checksum >= (uint32_t)HLIN_CHECKSUM_COUNT))
        {
            error = HLIN_INVALID_CFG;
        }
        else if (self->frameIndex[frame->id] != HLIN_NOT_MINE)
        {
            error = HLIN_INVALID_CFG;
        }
        else
        {
            self->frameIndex[frame->id] = row;
        }
    }
    return error;
}

HLIN_errCode_t HLIN_enuCreateInst(const HLIN_nodeCfg_t *cfg, HLIN_inst_t *self)
{
    HLIN_errCode_t error = HLIN_OK;
    if ((cfg == NULL) || (self == NULL))
    {
        error = HLIN_NULLPTR;
    }
    else
    {
        self->cfg    = *cfg;
        self->state  = HLIN_STATE_IDLE;
        UART_CH_t ch = self->cfg.uartCfg.channel;
        error        = HLIN_enuBuildIndex(self);
        if (error != HLIN_OK)
        {
        }
        else if (UART_enuInitCh(&self->cfg.uartCfg) != UART_OK)
        {
            error = HLIN_UART_ERROR;
        }
        else if (UART_enuLinEnableCh(ch) != UART_OK)
        {
            error = HLIN_UART_ERROR;
        }
        else if (UART_enuSetBreakCbfCh(ch, HLIN_vBreakDone, (uint32_t)self) != UART_OK)
        {
            error = HLIN_UART_ERROR;
        }
        else
        {
        }
    }
    return error;
}
