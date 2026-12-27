#ifndef HLIN_H
#define HLIN_H

#include <stdint.h>

#define HLIN_ID_COUNT (64U)
#define HLIN_DATA_MAX (8U)
#define HLIN_BYTE_MAX (0xFFU)

typedef enum
{
    HLIN_OK = 0,
    HLIN_NULLPTR,
    HLIN_INVALID_ID,
    HLIN_INVALID_LEN,
} HLIN_errCode_t;

HLIN_errCode_t HLIN_enuGetPid(uint8_t id, uint8_t *pid);
HLIN_errCode_t HLIN_enuCalcChecksum(uint8_t start, const uint8_t *data, uint8_t len, uint8_t *checksum);
#endif /* HLIN_H */