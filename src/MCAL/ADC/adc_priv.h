#ifndef ADC_PRIV_H
#define ADC_PRIV_H

#include <stdint.h>

typedef struct
{
    volatile uint32_t SR;    
    volatile uint32_t CR1;   
    volatile uint32_t CR2;   
    volatile uint32_t SMPR1; 
    volatile uint32_t SMPR2; 
    volatile uint32_t JOFR1; 
    volatile uint32_t JOFR2; 
    volatile uint32_t JOFR3; 
    volatile uint32_t JOFR4; 
    volatile uint32_t HTR;   
    volatile uint32_t LTR;   
    volatile uint32_t SQR1;   
    volatile uint32_t SQR2;  
    volatile uint32_t SQR3;  
    volatile uint32_t JSQR;  
    volatile uint32_t JDR1;  
    volatile uint32_t JDR2;  
    volatile uint32_t JDR3;  
    volatile uint32_t JDR4;  
    volatile uint32_t DR;    
} ADC_reg_t;

typedef struct
{
    volatile uint32_t RESERVED;
    volatile uint32_t CCR;
} ADC_commonReg_t;

#define ADC_ADC1_BASE   (0x40012000UL)
#define ADC_COMMON_BASE (0x40012300UL)

// /* ---- SR ---- */
// #define ADC_SR_AWD_POS   (0U)
// #define ADC_SR_EOC_POS   (1U)
// #define ADC_SR_JEOC_POS  (2U)
// #define ADC_SR_JSTRT_POS (3U)
// #define ADC_SR_STRT_POS  (4U)
// #define ADC_SR_OVR_POS   (5U)

// #define ADC_SR_EOC_MASK (1UL << ADC_SR_EOC_POS)
// #define ADC_SR_OVR_MASK (1UL << ADC_SR_OVR_POS)

// /* ---- CR1 ---- */
// #define ADC_CR1_EOCIE_POS (5U)
// #define ADC_CR1_SCAN_POS  (8U)
#define ADC_CR1_RES_POS   (24U)
// #define ADC_CR1_OVRIE_POS (26U)

// #define ADC_CR1_EOCIE_MASK (1UL << ADC_CR1_EOCIE_POS)
// #define ADC_CR1_SCAN_MASK  (1UL << ADC_CR1_SCAN_POS)
#define ADC_CR1_RES_MASK   (0x3U << ADC_CR1_RES_POS)
// #define ADC_CR1_OVRIE_MASK (1UL << ADC_CR1_OVRIE_POS)

// /* ---- CR2 ---- */
#define ADC_CR2_ADON_POS    (0U)
// #define ADC_CR2_CONT_POS    (1U)
// #define ADC_CR2_DMA_POS     (8U)
// #define ADC_CR2_DDS_POS     (9U)
// #define ADC_CR2_EOCS_POS    (10U)
// #define ADC_CR2_ALIGN_POS   (11U)
// #define ADC_CR2_EXTEN_POS   (28U)
// #define ADC_CR2_SWSTART_POS (30U)

#define ADC_CR2_ADON_MASK    (1UL << ADC_CR2_ADON_POS)
// #define ADC_CR2_CONT_MASK    (1UL << ADC_CR2_CONT_POS)
// #define ADC_CR2_DMA_MASK     (1UL << ADC_CR2_DMA_POS)
// #define ADC_CR2_DDS_MASK     (1UL << ADC_CR2_DDS_POS)
// #define ADC_CR2_EOCS_MASK    (1UL << ADC_CR2_EOCS_POS)
// #define ADC_CR2_ALIGN_MASK   (1UL << ADC_CR2_ALIGN_POS)
// #define ADC_CR2_EXTEN_MASK   (0x3UL << ADC_CR2_EXTEN_POS)
// #define ADC_CR2_SWSTART_MASK (1UL << ADC_CR2_SWSTART_POS)

// /* ---- SMPR1 / SMPR2: 3 bits per channel ---- */
#define ADC_SMP_WIDTH          (3U)
#define ADC_SMP_FIELD_MASK     (0x7U)
#define ADC_SMPR1_FIRST_CH     (10U) 

// /* ---- SQR1 / SQR3: 5 bits per sequence slot ---- */
// #define ADC_SQR1_L_POS     (20U) /* L = (number of conversions - 1) */
// #define ADC_SQR1_L_MASK    (0xFUL << ADC_SQR1_L_POS)
// #define ADC_SQR3_SQ1_POS   (0U)  /* first conversion in the sequence */
// #define ADC_SQR3_SQ1_MASK  (0x1FUL << ADC_SQR3_SQ1_POS)

// /* ---- DR ---- */
// #define ADC_DR_DATA_MASK (0xFFFFUL)

// /* ---- Common CCR ---- */
#define ADC_CCR_ADCPRE_POS  (16U)
// #define ADC_CCR_VBATE_POS   (22U)
#define ADC_CCR_TSVREFE_POS (23U)

#define ADC_CCR_ADCPRE_MASK  (0x3L << ADC_CCR_ADCPRE_POS)
// #define ADC_CCR_VBATE_MASK   (1UL << ADC_CCR_VBATE_POS)
#define ADC_CCR_TSVREFE_MASK (1UL << ADC_CCR_TSVREFE_POS)

#define ADC_T_STARTUP_US (10U)
#endif /* ADC_PRIV_H */
