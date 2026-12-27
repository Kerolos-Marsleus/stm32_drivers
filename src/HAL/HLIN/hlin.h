#ifndef HLIN_H
#define HLIN_H

#include <stdint.h>
#include <uart.h>

#define HLIN_ID_COUNT  (64U)
#define HLIN_DATA_MAX  (8U)
#define HLIN_BYTE_MAX  (0xFFU)
#define HLIN_SYNC_BYTE (0x55U)
typedef enum
{
    HLIN_OK = 0,
    HLIN_NULLPTR,
    HLIN_INVALID_ID,
    HLIN_INVALID_CH,
    HLIN_INVALID_LEN,
    HLIN_UART_ERROR,
    HLIN_BUSY,

} HLIN_errCode_t;

HLIN_errCode_t HLIN_enuGetPid(uint8_t id, uint8_t *pid);
HLIN_errCode_t HLIN_enuCalcChecksum(uint8_t start, const uint8_t *data, uint8_t len,
                                    uint8_t *checksum);
HLIN_errCode_t HLIN_enuSendHeader(UART_CH_t ch, uint8_t id);
#endif /* HLIN_H */