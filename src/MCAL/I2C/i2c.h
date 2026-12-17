#ifndef I2C_H
#define I2C_H

#include "gpio.h"
#include "i2c_cfg.h"
#include <stdint.h>

typedef enum
{
    I2C_CH_1 = 0,
    I2C_CH_2,
    I2C_CH_3,
    I2C_CH_COUNT
} I2C_ch_t;

typedef enum
{
    I2C_SPEED_STANDARD = 0,
    I2C_SPEED_FAST,
    I2C_SPEED_COUNT
} I2C_speed_t;

typedef enum
{
    I2C_STOP = 0,
    I2C_NO_STOP
} I2C_stop_t;

typedef enum
{
    I2C_DMA_NONE  = 0,
    I2C_DMA_TX_RX = 1 /* CR2.DMAEN (one bit for both directions) */
} I2C_dma_t;

typedef struct
{
    I2C_ch_t     channel;
    I2C_speed_t  speed;
    GPIO_pinId_t sclPin;
    GPIO_pinId_t sdaPin;
    GPIO_af_t    af;
} I2C_cfg_t;

typedef enum
{
    I2C_OK = 0,
    I2C_NULLPTR,
    I2C_INVALID_ID,
    I2C_INVALID_CFG,
    I2C_INVALID_ADDR,
    I2C_ZERO_LENGTH,
    I2C_RCC_ERROR,
    I2C_GPIO_ERROR,
    I2C_NVIC_ERROR,
    I2C_BUSY,
    I2C_BUS_BUSY, /* SR2.BUSY: the bus is held by someone else */
    I2C_NACK,
    I2C_ARB_LOST,  /* SR1.ARLO */
    I2C_BUS_ERROR, /* SR1.BERR */
    I2C_ERROR_COUNT
} I2C_errCode_t;

/* called from interrupt context when a transfer ends */
typedef void (*I2C_cbf_t)(I2C_errCode_t status, uint32_t context);

/* addr: 7-bit slave address (0x00–0x7F); the driver adds the R/W bit */
I2C_errCode_t I2C_enuInit(void);
I2C_errCode_t I2C_enuIsReadyAsync(I2C_id_t id, uint8_t addr, I2C_cbf_t cbf, uint32_t context);
I2C_errCode_t I2C_enuSendAsync(I2C_id_t id, uint8_t addr, const uint8_t *buf, uint16_t len,
                               I2C_stop_t stop, I2C_cbf_t cbf, uint32_t context);
I2C_errCode_t I2C_enuReceiveAsync(I2C_id_t id, uint8_t addr, uint8_t *buf, uint16_t len,
                                  I2C_stop_t stop, I2C_cbf_t cbf, uint32_t context);
I2C_errCode_t I2C_enuGetFlags(I2C_id_t id, uint16_t *sr1, uint16_t *sr2);

I2C_errCode_t I2C_enuSetDma(I2C_id_t id, I2C_dma_t dma);
I2C_errCode_t I2C_enuGetDataRegAddr(I2C_id_t id, uint32_t *addr);

I2C_errCode_t I2C_enuInitCh(const I2C_cfg_t *cfg);
I2C_errCode_t I2C_enuIsReadyAsyncCh(I2C_ch_t ch, uint8_t addr, I2C_cbf_t cbf, uint32_t context);
I2C_errCode_t I2C_enuSendAsyncCh(I2C_ch_t ch, uint8_t addr, const uint8_t *buf, uint16_t len,
                                 I2C_stop_t stop, I2C_cbf_t cbf, uint32_t context);
I2C_errCode_t I2C_enuReceiveAsyncCh(I2C_ch_t ch, uint8_t addr, uint8_t *buf, uint16_t len,
                                    I2C_stop_t stop, I2C_cbf_t cbf, uint32_t context);
I2C_errCode_t I2C_enuGetFlagsCh(I2C_ch_t ch, uint16_t *sr1, uint16_t *sr2);
#endif /* I2C_H */