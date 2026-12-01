#ifndef SPI_H
#define SPI_H
#include "gpio.h"
#include "spi_cfg.h"
typedef enum
{
    SPI_CH_1 = 0,
    SPI_CH_2,
    SPI_CH_3,
    SPI_CH_4,
    SPI_CH_COUNT
} SPI_ch_t;

typedef enum
{
    SPI_ROLE_SLAVE  = 0,    
    SPI_ROLE_MASTER = 1
} SPI_role_t;

typedef enum                
{
    SPI_MODE_0 = 0,         /* CPOL 0, CPHA 0: idle low,  sample 1st edge */
    SPI_MODE_1 = 1,         /* CPOL 0, CPHA 1: idle low,  sample 2nd edge */
    SPI_MODE_2 = 2,         /* CPOL 1, CPHA 0: idle high, sample 1st edge */
    SPI_MODE_3 = 3          /* CPOL 1, CPHA 1: idle high, sample 2nd edge */      
} SPI_mode_t;

typedef enum                /* CR1.BR[2:0]: f_SCK = f_PCLK / 2^(BR+1) */
{
    SPI_BAUD_DIV2 = 0,
    SPI_BAUD_DIV4,
    SPI_BAUD_DIV8,
    SPI_BAUD_DIV16,
    SPI_BAUD_DIV32,
    SPI_BAUD_DIV64,
    SPI_BAUD_DIV128,
    SPI_BAUD_DIV256
} SPI_baud_t;

typedef enum
{
    SPI_FRAME_8BIT  = 0,    
    SPI_FRAME_16BIT = 1
} SPI_frame_t;

typedef enum
{
    SPI_MSB_FIRST = 0,      
    SPI_LSB_FIRST = 1
} SPI_bitOrder_t;

typedef enum
{
    SPI_NSS_SOFTWARE = 0,   
    SPI_NSS_HW_INPUT,      
    SPI_NSS_HW_OUTPUT       
} SPI_nss_t;

typedef enum
{
    SPI_DIR_FULL_DUPLEX = 0,   
    SPI_DIR_RX_ONLY,           
    SPI_DIR_HALF_DUPLEX        
} SPI_direction_t;

typedef enum
{
    SPI_FORMAT_MOTOROLA = 0,  
    SPI_FORMAT_TI       = 1
} SPI_format_t;

typedef enum
{
    SPI_CRC_DISABLED = 0,     
    SPI_CRC_ENABLED  = 1
} SPI_crc_t;


/* ---------- configuration ---------- */
typedef struct
{
    SPI_ch_t        channel;
    SPI_role_t      role;
    SPI_mode_t      mode;
    SPI_baud_t      baud;
    SPI_frame_t     frame;
    SPI_bitOrder_t  bitOrder;
    SPI_nss_t       nss;
    SPI_direction_t direction;
    SPI_format_t    format;
    SPI_crc_t       crc;
    uint16_t        crcPolynomial;  
    GPIO_pinId_t   sckPin;
    GPIO_pinId_t   misoPin;
    GPIO_pinId_t   mosiPin;
    GPIO_pinId_t   nssPin;         
} SPI_cfg_t;

typedef enum
{
    SPI_OK = 0,
    SPI_NULLPTR,         /* a NULL buffer/callback pointer */
    SPI_INVALID_ID,      /* channel >= SPI_CH_COUNT */
    SPI_INVALID_CFG,     /* a cfg value out of range */
    SPI_RCC_ERROR,
    SPI_GPIO_ERROR,
    SPI_ZERO_LENGTH,     /* transfer of 0 bytes */
    SPI_BUSY,            /* an async transfer is still running */
    SPI_OVERRUN,         /* SR.OVR:    RX byte lost, not read in time */
    SPI_MODE_FAULT,      /* SR.MODF:   master saw NSS go low */
    SPI_CRC_ERROR,       /* SR.CRCERR: received CRC != computed CRC */
    SPI_FRAME_ERROR,     /* SR.FRE:    TI-mode frame error */
    SPI_ERROR_COUNT
} SPI_errCode_t;

SPI_errCode_t SPI_enuInit(void);
SPI_errCode_t SPI_enuTransferByte(SPI_id_t id, uint16_t txData, uint16_t *rxData); // blocking
#endif /* SPI_H */