#ifndef I2C_PRIV_H
#define I2C_PRIV_H

#include <stdint.h>

typedef struct
{
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t OAR1;
    volatile uint32_t OAR2;
    volatile uint32_t DR;
    volatile uint32_t SR1;
    volatile uint32_t SR2;
    volatile uint32_t CCR;
    volatile uint32_t TRISE;
    volatile uint32_t FLTR;
} I2C_reg_t;

#define I2C_I2C1_BASE (0x40005400UL)
#define I2C_I2C2_BASE (0x40005800UL)
#define I2C_I2C3_BASE (0x40005C00UL)

#define I2C_PIN_COUNT 2U
// /* ---- CR1 ---- */
#define I2C_CR1_PE_POS (0U)
// #define I2C_CR1_START_POS (8U)
// #define I2C_CR1_STOP_POS  (9U)
// #define I2C_CR1_ACK_POS   (10U)
// #define I2C_CR1_POS_POS   (11U)
#define I2C_CR1_SWRST_POS (15U)

#define I2C_CR1_PE_MASK (1UL << I2C_CR1_PE_POS)
// #define I2C_CR1_START_MASK (1UL << I2C_CR1_START_POS)
// #define I2C_CR1_STOP_MASK  (1UL << I2C_CR1_STOP_POS)
// #define I2C_CR1_ACK_MASK   (1UL << I2C_CR1_ACK_POS)
// #define I2C_CR1_POS_MASK   (1UL << I2C_CR1_POS_POS)
#define I2C_CR1_SWRST_MASK (1UL << I2C_CR1_SWRST_POS)

// /* ---- CR2 ---- */
#define I2C_CR2_FREQ_POS  (0U)
#define I2C_CR2_FREQ_MASK (0x3FUL << I2C_CR2_FREQ_POS)
// #define I2C_CR2_ITERREN_POS (8U)
// #define I2C_CR2_ITEVTEN_POS (9U)
// #define I2C_CR2_ITBUFEN_POS (10U)

#define I2C_CR2_FREQ_MASK (0x3FUL << I2C_CR2_FREQ_POS)
// #define I2C_CR2_ITERREN_MASK (1UL << I2C_CR2_ITERREN_POS)
// #define I2C_CR2_ITEVTEN_MASK (1UL << I2C_CR2_ITEVTEN_POS)
// #define I2C_CR2_ITBUFEN_MASK (1UL << I2C_CR2_ITBUFEN_POS)

// /* ---- SR1 ---- */
// #define I2C_SR1_SB_POS   (0U)
// #define I2C_SR1_ADDR_POS (1U)
// #define I2C_SR1_BTF_POS  (2U)
// #define I2C_SR1_RXNE_POS (6U)
// #define I2C_SR1_TXE_POS  (7U)
// #define I2C_SR1_BERR_POS (8U)
// #define I2C_SR1_ARLO_POS (9U)
// #define I2C_SR1_AF_POS   (10U)

// #define I2C_SR1_SB_MASK   (1UL << I2C_SR1_SB_POS)
// #define I2C_SR1_ADDR_MASK (1UL << I2C_SR1_ADDR_POS)
// #define I2C_SR1_BTF_MASK  (1UL << I2C_SR1_BTF_POS)
// #define I2C_SR1_RXNE_MASK (1UL << I2C_SR1_RXNE_POS)
// #define I2C_SR1_TXE_MASK  (1UL << I2C_SR1_TXE_POS)
// #define I2C_SR1_BERR_MASK (1UL << I2C_SR1_BERR_POS)
// #define I2C_SR1_ARLO_MASK (1UL << I2C_SR1_ARLO_POS)
// #define I2C_SR1_AF_MASK   (1UL << I2C_SR1_AF_POS)

// /* ---- SR2 ---- */
// #define I2C_SR2_MSL_POS  (0U)
// #define I2C_SR2_BUSY_POS (1U)
// #define I2C_SR2_TRA_POS  (2U)

// #define I2C_SR2_MSL_MASK  (1UL << I2C_SR2_MSL_POS)
// #define I2C_SR2_BUSY_MASK (1UL << I2C_SR2_BUSY_POS)
// #define I2C_SR2_TRA_MASK  (1UL << I2C_SR2_TRA_POS)

// /* ---- CCR ---- */
#define I2C_CCR_CCR_POS (0U)
#define I2C_CCR_DUTY_POS (14U)
#define I2C_CCR_FS_POS   (15U)

#define I2C_CCR_CCR_MASK (0xFFFUL << I2C_CCR_CCR_POS)
#define I2C_CCR_DUTY_MASK (1UL << I2C_CCR_DUTY_POS)
#define I2C_CCR_FS_MASK   (1UL << I2C_CCR_FS_POS)

// /* ---- TRISE ---- */
// #define I2C_TRISE_MASK (0x3FUL)

// /* ---- DR ---- */
// #define I2C_DR_DATA_MASK (0xFFUL)

// /* ---- protocol / timing limits (UM10204, RM0368 §18.6.8–9) ---- */
// #define I2C_ADDR_7BIT_MAX  (0x7FU)
// #define I2C_RW_WRITE       (0U)
// #define I2C_RW_READ        (1U)
#define I2C_SCL_SM_HZ (100000UL)
#define I2C_SCL_FM_HZ (400000UL)
#define I2C_TRISE_SM_NS    (1000UL)
#define I2C_TRISE_FM_NS    (300UL)
#define I2C_CCR_MIN_SM     (4U)
#define I2C_CCR_MIN_FM     (1U)
#define I2C_FREQ_MIN_MHZ (2U)
#define I2C_FREQ_MAX_MHZ (50U)

#endif /* I2C_PRIV_H */