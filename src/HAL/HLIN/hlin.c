#include "hlin.h"
#include <stddef.h>

static const uint8_t HLIN_pidTable[HLIN_ID_COUNT] = {
    0x80U, 0xC1U, 0x42U, 0x03U, 0xC4U, 0x85U, 0x06U, 0x47U, 0x08U, 0x49U, 0xCAU, 0x8BU, 0x4CU,
    0x0DU, 0x8EU, 0xCFU, 0x50U, 0x11U, 0x92U, 0xD3U, 0x14U, 0x55U, 0xD6U, 0x97U, 0xD8U, 0x99U,
    0x1AU, 0x5BU, 0x9CU, 0xDDU, 0x5EU, 0x1FU, 0x20U, 0x61U, 0xE2U, 0xA3U, 0x64U, 0x25U, 0xA6U,
    0xE7U, 0xA8U, 0xE9U, 0x6AU, 0x2BU, 0xECU, 0xADU, 0x2EU, 0x6FU, 0xF0U, 0xB1U, 0x32U, 0x73U,
    0xB4U, 0xF5U, 0x76U, 0x37U, 0x78U, 0x39U, 0xBAU, 0xFBU, 0x3CU, 0x7DU, 0xFEU, 0xBFU,
};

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