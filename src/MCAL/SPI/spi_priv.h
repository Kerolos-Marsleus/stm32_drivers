#ifndef SPI_PRIV_H
#define SPI_PRIV_H

#include <stdint.h>

typedef struct
{
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t SR;
    volatile uint32_t DR;
    volatile uint32_t CRCPR;
    volatile uint32_t RXCRCR;
    volatile uint32_t TXCRCR;
    volatile uint32_t I2SCFGR;
    volatile uint32_t I2SPR;
} SPI_reg_t;

#define SPI_SPI1_BASE 0x40013000U /* APB2 */
#define SPI_SPI2_BASE 0x40003800U /* APB1 */
#define SPI_SPI3_BASE 0x40003C00U /* APB1 */
#define SPI_SPI4_BASE 0x40013400U /* APB2 */

#define SPI_PIN_COUNT  3U
#define SPI_DUMMY_BYTE 0xFF
/* ---------- SPI_CR1 ---------- */
// #define SPI_CR1_CPHA_POS        0U
// #define SPI_CR1_CPOL_POS        1U
#define SPI_CR1_MODE_POS     0U /* CPOL:CPHA together = SPI mode 0..3 */
#define SPI_CR1_MODE_MASK    (0x3U << SPI_CR1_MODE_POS)
#define SPI_CR1_MSTR_POS     2U
#define SPI_CR1_MSTR_MASK    (1U << SPI_CR1_MSTR_POS)
#define SPI_CR1_BR_POS       3U /* BR[2:0] = bits 5:3 */
#define SPI_CR1_BR_MASK      (0x7U << SPI_CR1_BR_POS)
#define SPI_CR1_SPE_POS      6U
#define SPI_CR1_SPE_MASK     (1U << SPI_CR1_SPE_POS)
#define SPI_CR1_LSBFIRST_POS 7U
#define SPI_CR1_SSI_POS      8U
#define SPI_CR1_SSI_MASK     (1U << SPI_CR1_SSI_POS)
#define SPI_CR1_SSM_POS      9U
#define SPI_CR1_SSM_MASK     (1U << SPI_CR1_SSM_POS)
#define SPI_CR1_RXONLY_POS   10U
#define SPI_CR1_RXONLY_MASK  (1U << SPI_CR1_RXONLY_POS)
#define SPI_CR1_DFF_POS      11U
// #define SPI_CR1_CRCNEXT_POS     12U
#define SPI_CR1_CRCEN_POS 13U
// #define SPI_CR1_BIDIOE_POS      14U
#define SPI_CR1_BIDIMODE_POS  15U
#define SPI_CR1_BIDIMODE_MASK (1U << SPI_CR1_BIDIMODE_POS)

/* ---------- SPI_CR2 ---------- */
#define SPI_CR2_RXDMAEN_POS 0U
#define SPI_CR2_TXDMAEN_POS 1U
#define SPI_CR2_DMA_POS     SPI_CR2_RXDMAEN_POS 
#define SPI_CR2_DMA_MASK    (0x3U << SPI_CR2_DMA_POS)
#define SPI_CR2_SSOE_POS    2U
#define SPI_CR2_SSOE_MASK   (1U << SPI_CR2_SSOE_POS)
#define SPI_CR2_FRF_POS     4U
#define SPI_CR2_ERRIE_POS   5U
#define SPI_CR2_ERRIE_MASK  (1U << SPI_CR2_ERRIE_POS)
#define SPI_CR2_RXNEIE_POS  6U
#define SPI_CR2_RXNEIE_MASK (1U << SPI_CR2_RXNEIE_POS)
#define SPI_CR2_TXEIE_POS   7U

/* ---------- SPI_SR ---------- */
#define SPI_SR_RXNE_POS    0U
#define SPI_SR_RXNE_MASK   (1U << SPI_SR_RXNE_POS)
#define SPI_SR_TXE_POS     1U
#define SPI_SR_UDR_POS     3U
#define SPI_SR_CRCERR_POS  4U
#define SPI_SR_MODF_POS    5U
#define SPI_SR_OVR_POS     6U
#define SPI_SR_BSY_POS     7U
#define SPI_SR_FRE_POS     8U
#define SPI_SR_CRCERR_MASK (1U << SPI_SR_CRCERR_POS)
#define SPI_SR_MODF_MASK   (1U << SPI_SR_MODF_POS)
#define SPI_SR_OVR_MASK    (1U << SPI_SR_OVR_POS)
#define SPI_SR_FRE_MASK    (1U << SPI_SR_FRE_POS)
#define SPI_SR_ERR_MASK (SPI_SR_MODF_MASK | SPI_SR_OVR_MASK | SPI_SR_CRCERR_MASK | SPI_SR_FRE_MASK)
/* ---------- SPI_CRCPR ---------- */
#define SPI_CRCPR_MASK 0xFFFFU

#endif /* SPI_PRIV_H */