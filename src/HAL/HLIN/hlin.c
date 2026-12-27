#include "hlin.h"
#include <stddef.h>


static const uint8_t HLIN_pidTable[HLIN_ID_COUNT] = {
    0x80U, 0xC1U, 0x42U, 0x03U, 0xC4U, 0x85U, 0x06U, 0x47U, 0x08U, 0x49U, 0xCAU, 0x8BU, 0x4CU,
    0x0DU, 0x8EU, 0xCFU, 0x50U, 0x11U, 0x92U, 0xD3U, 0x14U, 0x55U, 0xD6U, 0x97U, 0xD8U, 0x99U,
    0x1AU, 0x5BU, 0x9CU, 0xDDU, 0x5EU, 0x1FU, 0x20U, 0x61U, 0xE2U, 0xA3U, 0x64U, 0x25U, 0xA6U,
    0xE7U, 0xA8U, 0xE9U, 0x6AU, 0x2BU, 0xECU, 0xADU, 0x2EU, 0x6FU, 0xF0U, 0xB1U, 0x32U, 0x73U,
    0xB4U, 0xF5U, 0x76U, 0x37U, 0x78U, 0x39U, 0xBAU, 0xFBU, 0x3CU, 0x7DU, 0xFEU, 0xBFU,
};

typedef enum
{
    HLIN_STATE_IDLE = 0,
    HLIN_STATE_TX_BREAK,
    HLIN_STATE_TX_SYNC,
    HLIN_STATE_TX_PID
} HLIN_state_t;

typedef struct
{
    volatile HLIN_state_t state;
    uint8_t               pid;
    uint8_t               txByte;
    uint8_t               rxByte;
} HLIN_node_t;
static HLIN_node_t HLIN_node[UART_CH_COUNT];

static void HLIN_vSendAndListen(UART_CH_t ch, HLIN_state_t next, uint8_t byte);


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

HLIN_errCode_t HLIN_enuSendHeader(UART_CH_t ch, uint8_t id)
{
    HLIN_errCode_t error = HLIN_OK;
    uint8_t        pid   = 0U;
    if ((uint32_t)ch >= (uint32_t)UART_CH_COUNT)
    {
        error = HLIN_INVALID_CH;
    }
    else if (HLIN_node[ch].state != HLIN_STATE_IDLE)
    {
        error = HLIN_BUSY;
    }
    else if (HLIN_enuGetPid(id, &pid) != HLIN_OK)
    {
        error = HLIN_INVALID_ID;
    }
    else
    {
        HLIN_node[ch].pid   = pid;
        HLIN_node[ch].state = HLIN_STATE_TX_BREAK;
        if (UART_enuSendBreakCh(ch) != UART_OK)
        {
            HLIN_node[ch].state = HLIN_STATE_IDLE;
            error               = HLIN_UART_ERROR;
        }
    }
    return error;
}

static void HLIN_vByteDone(UART_errCode_t status, uint32_t context)
{
    UART_CH_t ch = (UART_CH_t)context;
    (void)status;

    if (HLIN_node[ch].rxByte != HLIN_node[ch].txByte)
    {
        HLIN_node[ch].state = HLIN_STATE_IDLE;
    }
    else if (HLIN_node[ch].state == HLIN_STATE_TX_SYNC)
    {
        HLIN_vSendAndListen(ch, HLIN_STATE_TX_PID, HLIN_node[ch].pid);
    }
    else if (HLIN_node[ch].state == HLIN_STATE_TX_PID)
    {
        HLIN_node[ch].state = HLIN_STATE_IDLE;
    }
    else
    {
        HLIN_node[ch].state = HLIN_STATE_IDLE;
    }
}

static void HLIN_vSendAndListen(UART_CH_t ch, HLIN_state_t next, uint8_t byte)
{
    HLIN_node[ch].txByte = byte;
    HLIN_node[ch].state  = next;

    if (UART_enuRecvBufAsyncCh(ch, &HLIN_node[ch].rxByte, 1U, HLIN_vByteDone, (uint32_t)ch) !=
        UART_OK)
    {
        HLIN_node[ch].state = HLIN_STATE_IDLE;
    }
    else if (UART_enuSendByteCh(ch, byte) != UART_OK)
    {
        HLIN_node[ch].state = HLIN_STATE_IDLE;
    }
    else
    {
    }
}

static void HLIN_vBreakDone(UART_errCode_t status, uint32_t context)
{
    UART_CH_t ch = (UART_CH_t)context;
    (void)status;
    if (HLIN_node[ch].state == HLIN_STATE_TX_BREAK)
    {
        HLIN_vSendAndListen(ch, HLIN_STATE_TX_SYNC, HLIN_SYNC_BYTE);
    }
}

HLIN_errCode_t HLIN_enuInitCh(UART_CH_t ch)
{
    HLIN_errCode_t error = HLIN_OK;
    if ((uint32_t)ch >= (uint32_t)UART_CH_COUNT)
    {
        error = HLIN_INVALID_CH;
    }
    else if (UART_enuLinEnableCh(ch) != UART_OK)
    {
        error = HLIN_UART_ERROR;
    }
    else if (UART_enuSetBreakCbfCh(ch, HLIN_vBreakDone, (uint32_t)ch) != UART_OK)
    {
        error = HLIN_UART_ERROR;
    }else{
        HLIN_node[ch].state = HLIN_STATE_IDLE;
    }

    return error;
}
