#ifndef HLIN_H
#define HLIN_H

#include <stdint.h>
#include <uart.h>

#define HLIN_ID_COUNT  (64U)
#define HLIN_DATA_MAX  (8U)
#define HLIN_BYTE_MAX  (0xFFU)
#define HLIN_SYNC_BYTE (0x55U)
#define HLIN_NOT_MINE  (0xFFU)
#define HLIN_ID_MASK   (0x3FU)

typedef enum
{
    HLIN_DIR_PUBLISH = 0,
    HLIN_DIR_SUBSCRIBE,
    HLIN_DIR_COUNT
} HLIN_dir_t;

typedef enum
{
    HLIN_CHECKSUM_CLASSIC = 0,
    HLIN_CHECKSUM_ENHANCED,
    HLIN_CHECKSUM_COUNT
} HLIN_checksum_t;

typedef struct
{
    uint8_t         id;
    HLIN_dir_t      dir;
    uint8_t         len;
    HLIN_checksum_t checksum;
    uint8_t        *data;
} HLIN_frameCfg_t;

typedef struct
{
    UART_cfg_t             uartCfg;
    const HLIN_frameCfg_t *frames;
    uint8_t                frameCount;
} HLIN_nodeCfg_t;

typedef enum
{
    HLIN_STATE_IDLE = 0,
    HLIN_STATE_TX_BREAK,
    HLIN_STATE_TX_SYNC,
    HLIN_STATE_TX_PID,
    HLIN_STATE_TX_DATA
} HLIN_state_t;

typedef struct
{
    volatile HLIN_state_t state;
    uint8_t               pid;
    uint8_t               txByte;
    uint8_t               rxByte;
    HLIN_nodeCfg_t        cfg;
    uint8_t               frameIndex[HLIN_ID_COUNT];
    uint8_t               buf[HLIN_DATA_MAX + 1U];
    uint8_t               len;
    uint8_t               idx;
} HLIN_inst_t;

typedef enum
{
    HLIN_OK = 0,
    HLIN_NULLPTR,
    HLIN_INVALID_ID,
    HLIN_INVALID_CH,
    HLIN_INVALID_LEN,
    HLIN_UART_ERROR,
    HLIN_BUSY,
    HLIN_INVALID_CFG,
} HLIN_errCode_t;

HLIN_errCode_t HLIN_enuGetPid(uint8_t id, uint8_t *pid);
HLIN_errCode_t HLIN_enuCalcChecksum(uint8_t start, const uint8_t *data, uint8_t len,
                                    uint8_t *checksum);
HLIN_errCode_t HLIN_enuSendHeader(HLIN_inst_t *self, uint8_t id);
HLIN_errCode_t HLIN_enuCreateInst(const HLIN_nodeCfg_t *cfg, HLIN_inst_t *self);
#endif /* HLIN_H */