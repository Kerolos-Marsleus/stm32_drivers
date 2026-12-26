#ifndef UART_PRIV_H
#define UART_PRIV_H

#include <stdint.h>
#include <stddef.h>

typedef struct
{
    volatile uint32_t SR;
    volatile uint32_t DR;
    volatile uint32_t BRR;
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t CR3;
    volatile uint32_t GTPR;
} UART_reg_t;

_Static_assert(offsetof(UART_reg_t, GTPR) == 0x18U, "UART register map mismatch");

#define UART_USART1_BASE 0x40011000U 
#define UART_USART2_BASE 0x40004400U 
#define UART_USART6_BASE 0x40011400U 

#define UART_DIR_RX_MASK        0x1U
#define UART_DIR_TX_MASK        0x2U
#define UART_SR_RXNE_POS        5U   
#define UART_SR_RXNE_MASK       (1U << UART_SR_RXNE_POS)
#define UART_SR_TXE_POS         7U   
#define UART_SR_TXE_MASK        (1U << UART_SR_TXE_POS)
#define UART_SR_TC_POS          6U
#define UART_SR_TC_MASK         (1U << UART_SR_TC_POS)
#define UART_SR_LBD_POS         8U
#define UART_SR_LBD_MASK        (1U << UART_SR_LBD_POS)

/* CR1 bits */
#define UART_CR1_SBK_POS        0U
#define UART_CR1_SBK_MASK       (1U << UART_CR1_SBK_POS)
#define UART_CR1_RE_POS         2U   
#define UART_CR1_RXNEIE_POS     5U   
#define UART_CR1_RXNEIE_MASK    (1U << UART_CR1_RXNEIE_POS)
#define UART_CR1_TCIE_POS        6U
#define UART_CR1_TCIE_MASK       (1U << UART_CR1_TCIE_POS)
#define UART_CR1_TXEIE_POS      7U   
#define UART_CR1_TXEIE_MASK     (1U << UART_CR1_TXEIE_POS)
#define UART_CR1_PS_POS         9U   
#define UART_CR1_M_POS          12U  
#define UART_CR1_UE_POS         13U  
#define UART_CR1_OVER8_POS      15U   
#define UART_CR1_CFG_MASK       ((1U << UART_CR1_OVER8_POS) | (1U << UART_CR1_M_POS) | (3U << UART_CR1_PS_POS) | (3U << UART_CR1_RE_POS))

/* CR2 bits */
#define UART_CR2_STOP_POS       12U  
#define UART_CR2_STOP_MASK      (3U << UART_CR2_STOP_POS)
#define UART_CR2_LBDL_POS       5U
#define UART_CR2_LBDL_MASK      (1U << UART_CR2_LBDL_POS)
#define UART_CR2_LBDIE_POS      6U
#define UART_CR2_LBDIE_MASK     (1U << UART_CR2_LBDIE_POS)
#define UART_CR2_LINEN_POS      14U
#define UART_CR2_LINEN_MASK     (1U << UART_CR2_LINEN_POS)

/* BRR fields */
#define UART_BRR_MANTISSA_POS   4U   
#define UART_BRR_MANTISSA_MAX   4095U

#define UART_CR3_DMAR_POS    6U                         
#define UART_CR3_DMA_MASK    (3U << UART_CR3_DMAR_POS)   
#endif /* UART_PRIV_H */
