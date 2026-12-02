#include "spi.h"
#include "nvic.h"
#include "rcc.h"
#include "spi_cfg.h"
#include "spi_priv.h"
#include <stddef.h>

static SPI_errCode_t SPI_enuCheckCfg(const SPI_cfg_t *cfg);
static void          SPI_vIrqHandler(SPI_ch_t ch);

extern const SPI_cfg_t SPI_cfg[SPI_COUNT];

typedef struct
{
    const uint8_t    *txBuf;
    uint8_t          *rxBuf;
    uint16_t          len;
    volatile uint16_t idx;
    volatile uint8_t  busy;
    SPI_cbf_t         cbf;
    uint32_t          context;
} SPI_xfer_t;

static SPI_xfer_t SPI_xfer[SPI_CH_COUNT];

static const RCC_periph_t SPI_rccPeriph[SPI_CH_COUNT] = {
    [SPI_CH_1] = RCC_SPI1,
    [SPI_CH_2] = RCC_SPI2,
    [SPI_CH_3] = RCC_SPI3,
    [SPI_CH_4] = RCC_SPI4,
};

static const GPIO_af_t SPI_af[SPI_CH_COUNT] = {
    [SPI_CH_1] = GPIO_AF5,
    [SPI_CH_2] = GPIO_AF5,
    [SPI_CH_3] = GPIO_AF6,
    [SPI_CH_4] = GPIO_AF5,
};

static SPI_reg_t *const SPI_base[SPI_CH_COUNT] = {
    [SPI_CH_1] = (SPI_reg_t *)SPI_SPI1_BASE,
    [SPI_CH_2] = (SPI_reg_t *)SPI_SPI2_BASE,
    [SPI_CH_3] = (SPI_reg_t *)SPI_SPI3_BASE,
    [SPI_CH_4] = (SPI_reg_t *)SPI_SPI4_BASE,
};

static const NVIC_irq_t SPI_irq[SPI_CH_COUNT] = {
    [SPI_CH_1] = NVIC_IRQ_SPI1,
    [SPI_CH_2] = NVIC_IRQ_SPI2,
    [SPI_CH_3] = NVIC_IRQ_SPI3,
    [SPI_CH_4] = NVIC_IRQ_SPI4,
};

static SPI_errCode_t SPI_enuCheckCfg(const SPI_cfg_t *cfg)
{
    SPI_errCode_t error = SPI_OK;

    if (cfg->channel >= SPI_CH_COUNT)
    {
        error = SPI_INVALID_ID;
    }
    else if ((cfg->role > SPI_ROLE_MASTER) || (cfg->mode > SPI_MODE_3) ||
             (cfg->baud > SPI_BAUD_DIV256) || (cfg->frame > SPI_FRAME_16BIT) ||
             (cfg->bitOrder > SPI_LSB_FIRST) || (cfg->nss > SPI_NSS_HW_OUTPUT) ||
             (cfg->direction > SPI_DIR_HALF_DUPLEX) || (cfg->format > SPI_FORMAT_TI) ||
             (cfg->crc > SPI_CRC_ENABLED))
    {
        error = SPI_INVALID_CFG;
    }
    else if ((cfg->crc == SPI_CRC_ENABLED) && (cfg->crcPolynomial == 0U))
    {
        error = SPI_INVALID_CFG;
    }
    else
    {
        /* valid */
    }

    return error;
}

SPI_errCode_t SPI_enuInit(void)
{
    SPI_errCode_t error = SPI_OK;

    for (SPI_id_t id = 0U; (id < SPI_COUNT) && (error == SPI_OK); ++id)
    {
        SPI_ch_t ch  = SPI_CH_1;
        uint32_t cr1 = 0U;
        uint32_t cr2 = 0U;

        error = SPI_enuCheckCfg(&SPI_cfg[id]);

        if (error == SPI_OK)
        {
            ch = SPI_cfg[id].channel;
            if (RCC_enuPeriphClkCtrl(SPI_rccPeriph[ch], RCC_ENABLE) != RCC_OK)
            {
                error = SPI_RCC_ERROR;
            }
        }

        if (error == SPI_OK)
        {
            const GPIO_pinId_t *pins[SPI_PIN_COUNT] = {
                &SPI_cfg[id].sckPin,
                &SPI_cfg[id].misoPin,
                &SPI_cfg[id].mosiPin,
            };

            for (uint32_t p = 0U; (p < SPI_PIN_COUNT) && (error == SPI_OK); p++)
            {
                GPIO_pinCfg_t pinCfg = {
                    .port      = pins[p]->port,
                    .pin       = pins[p]->pin,
                    .outType   = GPIO_OUTPUT_PUSH_PULL,
                    .speed     = GPIO_SPEED_HIGH,
                    .mode      = GPIO_MODE_ALTERNATE,
                    .pupd      = GPIO_PUPD_NONE,
                    .af        = SPI_af[ch],
                    .initState = GPIO_PIN_STATE_HIGH, /* ignored in AF mode */
                };

                if (GPIO_enuPinInit(&pinCfg) != GPIO_OK)
                {
                    error = SPI_GPIO_ERROR;
                }
            }
        }

        if (error == SPI_OK)
        {
            /* cr1 and cr2 initialized with 0s */
            cr1 = ((uint32_t)SPI_cfg[id].mode << SPI_CR1_MODE_POS) |
                  ((uint32_t)SPI_cfg[id].role << SPI_CR1_MSTR_POS) |
                  ((uint32_t)SPI_cfg[id].baud << SPI_CR1_BR_POS) |
                  ((uint32_t)SPI_cfg[id].bitOrder << SPI_CR1_LSBFIRST_POS) |
                  ((uint32_t)SPI_cfg[id].frame << SPI_CR1_DFF_POS);

            cr2 = ((uint32_t)SPI_cfg[id].format << SPI_CR2_FRF_POS);

            // nss
            switch (SPI_cfg[id].nss)
            {
            case SPI_NSS_SOFTWARE:
            {
                cr1 |= (SPI_CR1_SSM_MASK);
                if (SPI_cfg[id].role == SPI_ROLE_MASTER)
                {
                    cr1 |= SPI_CR1_SSI_MASK;
                }
                break;
            }
            case SPI_NSS_HW_INPUT:
            {
                /* SSM = 0 & SSOE = 0; NSS is a already input by default because cr1 & 2 initialized
                 * with 0U*/
                break;
            }
            case SPI_NSS_HW_OUTPUT:
            {
                cr2 |= SPI_CR2_SSOE_MASK;
                break;
            }
            default:
            {
                error = SPI_INVALID_CFG;
                break;
            }
            }
            // direction

            switch (SPI_cfg[id].direction)
            {
            case SPI_DIR_FULL_DUPLEX:
            {
                /* BIDMODE & RXONLY are 0s by default*/
                break;
            }
            case SPI_DIR_RX_ONLY:
            {
                cr1 |= SPI_CR1_RXONLY_MASK;
                break;
            }
            case SPI_DIR_HALF_DUPLEX:
            {
                cr1 |= SPI_CR1_BIDIMODE_MASK;
                break;
            }
            default:
            {
                error = SPI_INVALID_CFG;
                break;
            }
            }
        }
        if (error == SPI_OK)
        {
            if (SPI_cfg[id].crc == SPI_CRC_ENABLED)
            {
                cr1 |= ((uint32_t)SPI_cfg[id].crc << SPI_CR1_CRCEN_POS);
                SPI_base[ch]->CRCPR = (uint16_t)SPI_cfg[id].crcPolynomial;
            }
        }

        /* 5. write config (SPI disabled) */
        if (error == SPI_OK)
        {
            SPI_base[ch]->CR1 = cr1;
            SPI_base[ch]->CR2 = cr2;
        }

        /* 6. enable: last */
        if (error == SPI_OK)
        {
            SPI_base[ch]->CR1 |= SPI_CR1_SPE_MASK;
            if (NVIC_enuEnableIRQ(SPI_irq[ch]) != NVIC_OK)
            {
                error = SPI_NVIC_ERROR;
            }
        }
    }

    return error;
}

SPI_errCode_t SPI_enuTransferByte(SPI_id_t id, uint16_t txData, uint16_t *rxData)
{
    SPI_errCode_t error = SPI_OK;
    SPI_ch_t      ch    = SPI_CH_1;

    if (id >= SPI_COUNT)
    {
        error = SPI_INVALID_ID;
    }
    else if (rxData == NULL)
    {
        error = SPI_NULLPTR;
    }
    else
    {
        ch = SPI_cfg[id].channel;

        while ((((uint32_t)SPI_base[ch]->SR >> SPI_SR_TXE_POS) & 0x1U) == 0U)
        {
            /* wait */
        }
        SPI_base[ch]->DR = txData;
        while ((((uint32_t)SPI_base[ch]->SR >> SPI_SR_RXNE_POS) & 0x1U) == 0U)
        {
            /*wait*/
        }
        *rxData = (uint16_t)SPI_base[ch]->DR;
    }

    return error;
}

SPI_errCode_t SPI_enuTransferAsync(SPI_id_t id, const uint8_t *txBuf, uint8_t *rxBuf, uint16_t len,
                                   SPI_cbf_t cbf, uint32_t context)
{
    SPI_errCode_t error = SPI_OK;
    SPI_ch_t      ch    = SPI_CH_1;

    if (id >= SPI_COUNT)
    {
        error = SPI_INVALID_ID;
    }
    else if ((txBuf == NULL) && (rxBuf == NULL))
    {
        error = SPI_NULLPTR; /* nothing to send and nothing to keep */
    }
    else if (len == 0U)
    {
        error = SPI_ZERO_LENGTH;
    }
    else
    {
        ch = SPI_cfg[id].channel;

        if (SPI_xfer[ch].busy != 0U)
        {
            error = SPI_BUSY;
        }
        else
        {
            SPI_xfer[ch].busy    = 1U;
            SPI_xfer[ch].cbf     = cbf;
            SPI_xfer[ch].idx     = 0U;
            SPI_xfer[ch].len     = len;
            SPI_xfer[ch].rxBuf   = rxBuf;
            SPI_xfer[ch].txBuf   = txBuf;
            SPI_xfer[ch].context = context;
            /* 2. enable RXNEIE */
            SPI_base[ch]->CR2 |= SPI_CR2_RXNEIE_MASK | SPI_CR2_ERRIE_MASK;

            /* 3. write the first byte (txBuf[0], or 0xFF if txBuf == NULL)          */
            SPI_base[ch]->DR = ((txBuf != NULL) ? txBuf[0] : SPI_DUMMY_BYTE);
        }
    }

    return error;
}

SPI_errCode_t SPI_enuSetDma(SPI_id_t id, SPI_dma_t dma)
{
    SPI_errCode_t error = SPI_OK;
    SPI_ch_t      ch    = SPI_CH_1;

    if (id >= SPI_COUNT)
    {
        error = SPI_INVALID_ID;
    }
    else if (dma > SPI_DMA_TX_RX)
    {
        error = SPI_INVALID_CFG;
    }
    else
    {
        ch = SPI_cfg[id].channel;

        /* RXDMAEN = bit 0, TXDMAEN = bit 1: the enum value is the bit pattern */
        uint32_t cr2 = SPI_base[ch]->CR2;
        cr2 &= ~SPI_CR2_DMA_MASK;
        cr2 |= ((uint32_t)dma << SPI_CR2_DMA_POS);
        SPI_base[ch]->CR2 = cr2;
    }

    return error;
}

SPI_errCode_t SPI_enuGetDataRegAddr(SPI_id_t id, uint32_t *addr)
{
    SPI_errCode_t error = SPI_OK;

    if (id >= SPI_COUNT)
    {
        error = SPI_INVALID_ID;
    }
    else if (addr == NULL)
    {
        error = SPI_NULLPTR;
    }
    else
    {
        *addr = (uint32_t)&SPI_base[SPI_cfg[id].channel]->DR;
    }

    return error;
}

static void SPI_vIrqHandler(SPI_ch_t ch)
{
    uint32_t sr = SPI_base[ch]->SR;
    if ((sr & SPI_SR_ERR_MASK) != 0U)
    {
        SPI_errCode_t error = SPI_OK;
        if ((sr & SPI_SR_MODF_MASK) != 0U)
        {
            SPI_base[ch]->CR1 |= (SPI_CR1_SPE_MASK | SPI_CR1_MSTR_MASK);
            error = SPI_MODE_FAULT;
        }
        if ((sr & SPI_SR_OVR_MASK) != 0U)
        {
            (void)SPI_base[ch]->DR;
            (void)SPI_base[ch]->SR;
            if (error == SPI_OK)
            {
                error = SPI_OVERRUN;
            }
        }
        if ((sr & SPI_SR_CRCERR_MASK) != 0U)
        {
            SPI_base[ch]->SR = ~(SPI_SR_CRCERR_MASK);
            if (error == SPI_OK)
            {
                error = SPI_CRC_ERROR;
            }
        }
        if ((sr & SPI_SR_FRE_MASK) != 0U)
        {

            if (error == SPI_OK)
            {
                error = SPI_FRAME_ERROR;
            }
        }

        SPI_base[ch]->CR2 &= ~(SPI_CR2_RXNEIE_MASK | SPI_CR2_ERRIE_MASK);
        SPI_xfer[ch].busy = 0U;
        if (SPI_xfer[ch].cbf != NULL)
        {
            SPI_xfer[ch].cbf(error,SPI_xfer[ch].context);
        }
    }
    else
    {

        if (((sr & SPI_SR_RXNE_MASK) != 0U) && ((SPI_base[ch]->CR2 & SPI_CR2_RXNEIE_MASK) != 0U))
        {
            /* reading dr will clear the RXNE*/
            uint8_t rxByte = (uint8_t)SPI_base[ch]->DR;
            if (SPI_xfer[ch].rxBuf != NULL)
            {
                SPI_xfer[ch].rxBuf[SPI_xfer[ch].idx] = rxByte;
            }
            SPI_xfer[ch].idx++;

            // transfer again
            if (SPI_xfer[ch].idx < SPI_xfer[ch].len)
            {
                SPI_base[ch]->DR = (SPI_xfer[ch].txBuf != NULL)
                                       ? SPI_xfer[ch].txBuf[SPI_xfer[ch].idx]
                                       : SPI_DUMMY_BYTE;
            }
            else
            {
                SPI_base[ch]->CR2 &= ~(SPI_CR2_RXNEIE_MASK | SPI_CR2_ERRIE_MASK);
                SPI_xfer[ch].busy = 0U;
                if (SPI_xfer[ch].cbf != NULL)
                {
                    SPI_xfer[ch].cbf(SPI_OK,SPI_xfer[ch].context);
                }
            }
        }
    }
}

void SPI1_IRQHandler(void)
{
    SPI_vIrqHandler(SPI_CH_1);
}
void SPI2_IRQHandler(void)
{
    SPI_vIrqHandler(SPI_CH_2);
}
void SPI3_IRQHandler(void)
{
    SPI_vIrqHandler(SPI_CH_3);
}
void SPI4_IRQHandler(void)
{
    SPI_vIrqHandler(SPI_CH_4);
}