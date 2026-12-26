#include "i2c.h"
#include "gpio.h"
#include "i2c_cfg.h"
#include "i2c_priv.h"
#include "nvic.h"
#include "rcc.h"
#include <stddef.h>

typedef enum
{
    I2C_OP_WRITE = 0,
    I2C_OP_READ,
    I2C_OP_IS_READY
} I2C_op_t;

typedef struct
{
    const uint8_t    *txBuf;
    uint8_t          *rxBuf;
    uint16_t          len;
    volatile uint16_t idx;
    volatile uint8_t  busy;
    uint8_t           addr;
    I2C_op_t          op;
    I2C_stop_t        stop;
    I2C_cbf_t         cbf;
    uint32_t          context;
} I2C_xfer_t;

static I2C_errCode_t I2C_enuCheckCfg(const I2C_cfg_t *cfg);
static void          I2C_vEvIrqHandler(I2C_ch_t ch);
static void          I2C_vErIrqHandler(I2C_ch_t ch);
static void          I2C_vFinish(I2C_ch_t ch, I2C_errCode_t status);

extern const I2C_cfg_t I2C_cfg[I2C_COUNT];

static I2C_xfer_t I2C_xfer[I2C_CH_COUNT];

static const RCC_periph_t I2C_rccPeriph[I2C_CH_COUNT] = {
    [I2C_CH_1] = RCC_I2C1,
    [I2C_CH_2] = RCC_I2C2,
    [I2C_CH_3] = RCC_I2C3,
};

static I2C_reg_t *const I2C_base[I2C_CH_COUNT] = {
    [I2C_CH_1] = (I2C_reg_t *)I2C_I2C1_BASE,
    [I2C_CH_2] = (I2C_reg_t *)I2C_I2C2_BASE,
    [I2C_CH_3] = (I2C_reg_t *)I2C_I2C3_BASE,
};

static const NVIC_irq_t I2C_evIrq[I2C_CH_COUNT] = {
    [I2C_CH_1] = NVIC_IRQ_I2C1_EV,
    [I2C_CH_2] = NVIC_IRQ_I2C2_EV,
    [I2C_CH_3] = NVIC_IRQ_I2C3_EV,
};

static const NVIC_irq_t I2C_erIrq[I2C_CH_COUNT] = {
    [I2C_CH_1] = NVIC_IRQ_I2C1_ER,
    [I2C_CH_2] = NVIC_IRQ_I2C2_ER,
    [I2C_CH_3] = NVIC_IRQ_I2C3_ER,
};

/* datasheet Table 9 (48-pin F401CC): SDA of I2C2/I2C3 is on AF9 */
static const GPIO_af_t I2C_sclAf[I2C_CH_COUNT] = {
    [I2C_CH_1] = GPIO_AF4,
    [I2C_CH_2] = GPIO_AF4,
    [I2C_CH_3] = GPIO_AF4,
};

static const GPIO_af_t I2C_sdaAf[I2C_CH_COUNT] = {
    [I2C_CH_1] = GPIO_AF4,
    [I2C_CH_2] = GPIO_AF9,
    [I2C_CH_3] = GPIO_AF9,
};

static I2C_errCode_t I2C_enuCheckCfg(const I2C_cfg_t *cfg)
{
    I2C_errCode_t error = I2C_OK;

    if (cfg->channel >= I2C_CH_COUNT)
    {
        error = I2C_INVALID_ID;
    }
    else if (cfg->speed >= I2C_SPEED_COUNT)
    {
        error = I2C_INVALID_CFG;
    }
    else
    {
        /* valid */
    }

    return error;
}
I2C_errCode_t I2C_enuInitCh(const I2C_cfg_t *cfg)
{
    I2C_errCode_t error   = I2C_OK;
    I2C_ch_t      ch      = I2C_CH_1;
    uint32_t      freqMhz = 0U;
    uint32_t      pclk    = 0U;

    if (cfg == NULL)
    {
        error = I2C_NULLPTR;
    }
    else
    {
        error = I2C_enuCheckCfg(cfg);
    }

    if (error == I2C_OK)
    {
        ch = cfg->channel;
        if (RCC_enuPeriphClkCtrl(I2C_rccPeriph[ch], RCC_ENABLE) != RCC_OK)
        {
            error = I2C_RCC_ERROR;
        }
    }

    if (error == I2C_OK)
    {
        const GPIO_pinId_t *pins[I2C_PIN_COUNT] = {
            &cfg->sclPin,
            &cfg->sdaPin,
        };
        const GPIO_af_t afs[I2C_PIN_COUNT] = {
            I2C_sclAf[ch],
            I2C_sdaAf[ch],
        };

        for (uint32_t pin = 0U; (pin < I2C_PIN_COUNT) && (error == I2C_OK); ++pin)
        {
            GPIO_pinCfg_t pinCfg = {
                .port      = pins[pin]->port,
                .pin       = pins[pin]->pin,
                .outType   = GPIO_OUTPUT_OPEN_DRAIN,
                .speed     = GPIO_SPEED_HIGH,
                .mode      = GPIO_MODE_ALTERNATE,
                .pupd      = GPIO_PUPD_NONE,
                .af        = afs[pin],
                .initState = GPIO_PIN_STATE_HIGH,
            };

            if (GPIO_enuPinInit(&pinCfg) != GPIO_OK)
            {
                error = I2C_GPIO_ERROR;
            }
        }
    }

    if (error == I2C_OK)
    {
        /* SWRST pulse: frees a bus stuck BUSY after a reset mid-transfer (also clears PE) */
        I2C_base[ch]->CR1 |= I2C_CR1_SWRST_MASK;
        I2C_base[ch]->CR1 &= ~I2C_CR1_SWRST_MASK;

        if (RCC_enuApbClkFreqGet(RCC_BUS_APB1, &pclk) != RCC_OK)
        {
            error = I2C_RCC_ERROR;
        }
        else
        {
            freqMhz = pclk / 1000000UL;
            if ((freqMhz >= I2C_FREQ_MIN_MHZ) && (freqMhz <= I2C_FREQ_MAX_MHZ))
            {
                uint32_t cr2 = I2C_base[ch]->CR2;
                cr2 &= ~I2C_CR2_FREQ_MASK;
                cr2 |= ((freqMhz << I2C_CR2_FREQ_POS) & I2C_CR2_FREQ_MASK);
                I2C_base[ch]->CR2 = cr2;
            }
            else
            {
                error = I2C_INVALID_CFG;
            }
        }
    }

    if (error == I2C_OK)
    {
        uint32_t ccr;
        uint32_t ccrMin;

        if (cfg->speed == I2C_SPEED_STANDARD)
        {
            ccr    = pclk / (2UL * I2C_SCL_SM_HZ);
            ccrMin = I2C_CCR_MIN_SM;
        }
        else
        {
            const uint32_t div = 3UL * I2C_SCL_FM_HZ;
            /* round up so SCL never exceeds 400 kHz */
            ccr    = (pclk + div - 1UL) / div;
            ccrMin = I2C_CCR_MIN_FM;
        }

        if ((ccr < ccrMin) || (ccr > I2C_CCR_CCR_MASK))
        {
            error = I2C_INVALID_CFG;
        }
        else
        {
            uint32_t ccrRegValue = (ccr << I2C_CCR_CCR_POS) & I2C_CCR_CCR_MASK;
            if (cfg->speed == I2C_SPEED_FAST)
            {
                ccrRegValue |= I2C_CCR_FS_MASK;
            }
            I2C_base[ch]->CCR = ccrRegValue;

            if (cfg->speed == I2C_SPEED_STANDARD)
            {
                I2C_base[ch]->TRISE = ((I2C_TRISE_SM_NS * freqMhz) / 1000UL) + 1UL;
            }
            else
            {
                I2C_base[ch]->TRISE = ((I2C_TRISE_FM_NS * freqMhz) / 1000UL) + 1UL;
            }

            I2C_base[ch]->CR1 |= I2C_CR1_PE_MASK;

            if (NVIC_enuEnableIRQ(I2C_evIrq[ch]) != NVIC_OK)
            {
                error = I2C_NVIC_ERROR;
            }
            else if (NVIC_enuEnableIRQ(I2C_erIrq[ch]) != NVIC_OK)
            {
                error = I2C_NVIC_ERROR;
            }
            else
            {
                /* channel ready */
            }
        }
    }

    return error;
}

I2C_errCode_t I2C_enuInit(void)
{
    I2C_errCode_t error = I2C_OK;

    for (I2C_id_t id = 0U; (id < I2C_COUNT) && (error == I2C_OK); ++id)
    {
        error = I2C_enuInitCh(&I2C_cfg[id]);
    }

    return error;
}

static I2C_errCode_t I2C_enuWaitStop(I2C_ch_t ch)
{
    uint32_t timeout = I2C_STOP_TIMEOUT;

    while (((I2C_base[ch]->CR1 & I2C_CR1_STOP_MASK) != 0U) && (timeout > 0U))
    {
        timeout--;
    }
    return (timeout > 0U) ? I2C_OK : I2C_BUS_BUSY;
}

I2C_errCode_t I2C_enuIsReadyAsyncCh(I2C_ch_t ch, uint8_t addr, I2C_cbf_t cbf, uint32_t context)
{
    I2C_errCode_t error = I2C_OK;

    if ((uint32_t)ch >= I2C_CH_COUNT)
    {
        error = I2C_INVALID_ID;
    }
    else if (addr > I2C_ADDR_7BIT_MAX)
    {
        error = I2C_INVALID_ADDR;
    }
    else if (cbf == NULL)
    {
        error = I2C_NULLPTR;
    }
    else if (I2C_xfer[ch].busy != 0U)
    {
        error = I2C_BUSY;
    }
    else if (I2C_enuWaitStop(ch) != I2C_OK)
    {
        error = I2C_BUS_BUSY;
    }
    else if ((I2C_base[ch]->SR2 & I2C_SR2_BUSY_MASK) != 0U)
    {
        error = I2C_BUS_BUSY;
    }
    else
    {
        I2C_xfer[ch].addr    = addr;
        I2C_xfer[ch].cbf     = cbf;
        I2C_xfer[ch].context = context;
        I2C_xfer[ch].busy    = 1U;
        I2C_xfer[ch].op      = I2C_OP_IS_READY;
        I2C_base[ch]->CR1 |= I2C_CR1_START_MASK;
        I2C_base[ch]->CR2 |= I2C_CR2_ITEVTEN_MASK | I2C_CR2_ITERREN_MASK;
    }

    return error;
}

I2C_errCode_t I2C_enuIsReadyAsync(I2C_id_t id, uint8_t addr, I2C_cbf_t cbf, uint32_t context)
{
    I2C_errCode_t error = I2C_INVALID_ID;

    if ((uint32_t)id < I2C_COUNT)
    {
        error = I2C_enuIsReadyAsyncCh(I2C_cfg[id].channel, addr, cbf, context);
    }

    return error;
}

I2C_errCode_t I2C_enuSendAsyncCh(I2C_ch_t ch, uint8_t addr, const uint8_t *buf, uint16_t len,
                                 I2C_stop_t stop, I2C_cbf_t cbf, uint32_t context)
{
    I2C_errCode_t error = I2C_OK;

    if ((uint32_t)ch >= I2C_CH_COUNT)
    {
        error = I2C_INVALID_ID;
    }
    else if (addr > I2C_ADDR_7BIT_MAX)
    {
        error = I2C_INVALID_ADDR;
    }
    else if ((buf == NULL) || (cbf == NULL))
    {
        error = I2C_NULLPTR;
    }
    else if (len == 0U)
    {
        error = I2C_ZERO_LENGTH;
    }
    else if (I2C_xfer[ch].busy != 0U)
    {
        error = I2C_BUSY;
    }
    else if (I2C_enuWaitStop(ch) != I2C_OK)
    {
        error = I2C_BUS_BUSY;
    }
    else if (((I2C_base[ch]->SR2 & I2C_SR2_BUSY_MASK) != 0U) &&
             ((I2C_base[ch]->SR2 & I2C_SR2_MSL_MASK) == 0U))
    {
        error = I2C_BUS_BUSY;
    }
    else
    {
        I2C_xfer[ch].txBuf   = buf;
        I2C_xfer[ch].len     = len;
        I2C_xfer[ch].idx     = 0U;
        I2C_xfer[ch].addr    = addr;
        I2C_xfer[ch].stop    = stop;
        I2C_xfer[ch].op      = I2C_OP_WRITE;
        I2C_xfer[ch].cbf     = cbf;
        I2C_xfer[ch].context = context;
        I2C_xfer[ch].busy    = 1U;

        I2C_base[ch]->CR1 |= I2C_CR1_START_MASK;
        I2C_base[ch]->CR2 |= I2C_CR2_ITEVTEN_MASK | I2C_CR2_ITERREN_MASK | I2C_CR2_ITBUFEN_MASK;
    }

    return error;
}

I2C_errCode_t I2C_enuSendAsync(I2C_id_t id, uint8_t addr, const uint8_t *buf, uint16_t len,
                               I2C_stop_t stop, I2C_cbf_t cbf, uint32_t context)
{
    I2C_errCode_t error = I2C_INVALID_ID;

    if ((uint32_t)id < I2C_COUNT)
    {
        error = I2C_enuSendAsyncCh(I2C_cfg[id].channel, addr, buf, len, stop, cbf, context);
    }

    return error;
}

I2C_errCode_t I2C_enuReceiveAsyncCh(I2C_ch_t ch, uint8_t addr, uint8_t *buf, uint16_t len,
                                    I2C_stop_t stop, I2C_cbf_t cbf, uint32_t context)
{
    I2C_errCode_t error = I2C_OK;

    if ((uint32_t)ch >= I2C_CH_COUNT)
    {
        error = I2C_INVALID_ID;
    }
    else if (addr > I2C_ADDR_7BIT_MAX)
    {
        error = I2C_INVALID_ADDR;
    }
    else if ((buf == NULL) || (cbf == NULL))
    {
        error = I2C_NULLPTR;
    }
    else if (len == 0U)
    {
        error = I2C_ZERO_LENGTH;
    }
    else if (stop == I2C_NO_STOP)
    {
        error = I2C_INVALID_CFG;
    }
    else if (I2C_xfer[ch].busy != 0U)
    {
        error = I2C_BUSY;
    }
    else if (I2C_enuWaitStop(ch) != I2C_OK)
    {
        error = I2C_BUS_BUSY;
    }
    else if (((I2C_base[ch]->SR2 & I2C_SR2_BUSY_MASK) != 0U) &&
             ((I2C_base[ch]->SR2 & I2C_SR2_MSL_MASK) == 0U))
    {
        error = I2C_BUS_BUSY;
    }
    else
    {
        I2C_xfer[ch].rxBuf   = buf;
        I2C_xfer[ch].len     = len;
        I2C_xfer[ch].idx     = 0U;
        I2C_xfer[ch].addr    = addr;
        I2C_xfer[ch].stop    = stop;
        I2C_xfer[ch].op      = I2C_OP_READ;
        I2C_xfer[ch].cbf     = cbf;
        I2C_xfer[ch].context = context;
        I2C_xfer[ch].busy    = 1U;

        I2C_base[ch]->CR1 |= I2C_CR1_ACK_MASK; /* ACK each received byte */
        I2C_base[ch]->CR1 |= I2C_CR1_START_MASK;
        I2C_base[ch]->CR2 |= I2C_CR2_ITEVTEN_MASK | I2C_CR2_ITERREN_MASK | I2C_CR2_ITBUFEN_MASK;
    }

    return error;
}

I2C_errCode_t I2C_enuReceiveAsync(I2C_id_t id, uint8_t addr, uint8_t *buf, uint16_t len,
                                  I2C_stop_t stop, I2C_cbf_t cbf, uint32_t context)
{
    I2C_errCode_t error = I2C_INVALID_ID;

    if ((uint32_t)id < I2C_COUNT)
    {
        error = I2C_enuReceiveAsyncCh(I2C_cfg[id].channel, addr, buf, len, stop, cbf, context);
    }

    return error;
}

I2C_errCode_t I2C_enuGetFlagsCh(I2C_ch_t ch, uint16_t *sr1, uint16_t *sr2)
{
    I2C_errCode_t error = I2C_OK;

    if ((uint32_t)ch >= I2C_CH_COUNT)
    {
        error = I2C_INVALID_ID;
    }
    else if ((sr1 == NULL) || (sr2 == NULL))
    {
        error = I2C_NULLPTR;
    }
    else if (I2C_xfer[ch].busy != 0U)
    {
        /* during a transfer only the ISR reads SR1/SR2: SR1 then SR2 clears ADDR (EV6) */
        error = I2C_BUSY;
    }
    else
    {
        *sr1 = (uint16_t)I2C_base[ch]->SR1;
        *sr2 = (uint16_t)I2C_base[ch]->SR2;
    }

    return error;
}

I2C_errCode_t I2C_enuGetFlags(I2C_id_t id, uint16_t *sr1, uint16_t *sr2)
{
    I2C_errCode_t error = I2C_INVALID_ID;

    if ((uint32_t)id < I2C_COUNT)
    {
        error = I2C_enuGetFlagsCh(I2C_cfg[id].channel, sr1, sr2);
    }

    return error;
}

static void I2C_vFinish(I2C_ch_t ch, I2C_errCode_t status)
{
    const I2C_cbf_t cbf     = I2C_xfer[ch].cbf;
    const uint32_t  context = I2C_xfer[ch].context;

    I2C_base[ch]->CR2 &= ~(I2C_CR2_ITEVTEN_MASK | I2C_CR2_ITERREN_MASK | I2C_CR2_ITBUFEN_MASK);
    I2C_xfer[ch].busy = 0U;

    if (cbf != NULL)
    {
        cbf(status, context);
    }
}

static void I2C_vEvIrqHandler(I2C_ch_t ch)
{
    const uint32_t cr1 = I2C_base[ch]->CR1;
    const uint32_t sr1 = I2C_base[ch]->SR1;
    if ((sr1 & I2C_SR1_SB_MASK) != 0U)
    {
        uint32_t rw = I2C_RW_WRITE;
        if (I2C_xfer[ch].op == I2C_OP_READ)
        {
            rw = I2C_RW_READ;
        }
        I2C_base[ch]->DR = ((uint32_t)I2C_xfer[ch].addr << 1U) | rw;
    }
    else if ((sr1 & I2C_SR1_ADDR_MASK) != 0U)
    {

        if (I2C_xfer[ch].op == I2C_OP_IS_READY)
        {
            (void)I2C_base[ch]->SR2;
            I2C_base[ch]->CR1 |= I2C_CR1_STOP_MASK;
            I2C_vFinish(ch, I2C_OK);
        }
        else if (I2C_xfer[ch].op == I2C_OP_READ)
        {
            if (I2C_xfer[ch].len == 1U)
            {
                I2C_base[ch]->CR1 &= ~I2C_CR1_ACK_MASK;
                (void)I2C_base[ch]->SR2;
                I2C_base[ch]->CR1 |= I2C_CR1_STOP_MASK;
            }
            else
            {
                (void)I2C_base[ch]->SR2;
            }
        }
        else
        {
            /* I2C_OP_WRITE*/
            (void)I2C_base[ch]->SR2;
        }
    }
    else if (((sr1 & I2C_SR1_BTF_MASK) != 0U) && (I2C_xfer[ch].op == I2C_OP_WRITE) &&
             ((cr1 & I2C_CR1_START_MASK) == 0U))
    {
        if (I2C_xfer[ch].idx < I2C_xfer[ch].len)
        {
            I2C_base[ch]->DR = I2C_xfer[ch].txBuf[I2C_xfer[ch].idx];
            I2C_xfer[ch].idx++;
        }
        else
        {
            if (I2C_xfer[ch].stop == I2C_STOP)
            {
                I2C_base[ch]->CR1 |= I2C_CR1_STOP_MASK; /* EV8_2: last byte fully sent */
            }
            I2C_vFinish(ch, I2C_OK);
        }
    }
    else if (((sr1 & I2C_SR1_TXE_MASK) != 0U) && (I2C_xfer[ch].op == I2C_OP_WRITE) &&
             ((cr1 & I2C_CR1_START_MASK) == 0U))
    {
        if (I2C_xfer[ch].idx < I2C_xfer[ch].len)
        {
            I2C_base[ch]->DR = I2C_xfer[ch].txBuf[I2C_xfer[ch].idx];
            I2C_xfer[ch].idx++;
        }
        else
        {
            I2C_base[ch]->CR2 &= ~I2C_CR2_ITBUFEN_MASK;
        }
    }
    else if (((sr1 & I2C_SR1_RXNE_MASK) != 0U) && (I2C_xfer[ch].op == I2C_OP_READ))
    {
        I2C_xfer[ch].rxBuf[I2C_xfer[ch].idx] = (uint8_t)I2C_base[ch]->DR;
        I2C_xfer[ch].idx++;
        if (I2C_xfer[ch].idx == I2C_xfer[ch].len)
        {
            I2C_vFinish(ch, I2C_OK);
        }
        else if ((I2C_xfer[ch].len - I2C_xfer[ch].idx) == 1U)
        {
            I2C_base[ch]->CR1 &= ~I2C_CR1_ACK_MASK;
            I2C_base[ch]->CR1 |= I2C_CR1_STOP_MASK;
        }
        else
        {
            /* more bytes to come: ACK stays 1 */
        }
    }
    else
    {
        /* flag not used by this driver */
    }
}

static void I2C_vErIrqHandler(I2C_ch_t ch)
{
    const uint32_t sr1 = I2C_base[ch]->SR1;

    if ((sr1 & I2C_SR1_AF_MASK) != 0U)
    {
        I2C_base[ch]->SR1 = ~I2C_SR1_AF_MASK;
        I2C_base[ch]->CR1 |= I2C_CR1_STOP_MASK;
        I2C_vFinish(ch, I2C_NACK);
    }
    else if ((sr1 & I2C_SR1_ARLO_MASK) != 0U)
    {
        I2C_base[ch]->SR1 = ~I2C_SR1_ARLO_MASK;
        I2C_vFinish(ch, I2C_ARB_LOST);
    }
    else if ((sr1 & I2C_SR1_BERR_MASK) != 0U)
    {
        I2C_base[ch]->SR1 = ~I2C_SR1_BERR_MASK;
        I2C_base[ch]->CR1 |= I2C_CR1_STOP_MASK;
        I2C_vFinish(ch, I2C_BUS_ERROR);
    }
    else
    {
        /* flag not used by this driver */
    }
}

void I2C1_EV_IRQHandler(void)
{
    I2C_vEvIrqHandler(I2C_CH_1);
}
void I2C1_ER_IRQHandler(void)
{
    I2C_vErIrqHandler(I2C_CH_1);
}
void I2C2_EV_IRQHandler(void)
{
    I2C_vEvIrqHandler(I2C_CH_2);
}
void I2C2_ER_IRQHandler(void)
{
    I2C_vErIrqHandler(I2C_CH_2);
}
void I2C3_EV_IRQHandler(void)
{
    I2C_vEvIrqHandler(I2C_CH_3);
}
void I2C3_ER_IRQHandler(void)
{
    I2C_vErIrqHandler(I2C_CH_3);
}
