#include "hspi.h"
#include "hspi_cfg.h"
#include "spi_cfg.h"

const HSPI_cfg_t HSPI_cfg[HSPI_COUNT] =
{
    [HSPI_LOOPBACK] =
    {
        .spi  = SPI_LOOPBACK,
        .mode = HSPI_MODE_DMA,
        .rxDma =
        {
            .controller = DMA_2,
            .stream     = DMA_STREAM_2,       
            .channel    = DMA_CHANNEL_3,
            .priority   = DMA_PRIORITY_HIGH, 
        },
        .txDma =
        {
            .controller = DMA_2,
            .stream     = DMA_STREAM_3,       /* SPI1_TX: S5 is USART1_RX's */
            .channel    = DMA_CHANNEL_3,
            .priority   = DMA_PRIORITY_MEDIUM,
        },
    },
};