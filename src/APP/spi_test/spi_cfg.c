#include "spi_cfg.h"
#include "spi.h"

const SPI_cfg_t SPI_cfg[SPI_COUNT] = {[SPI_LOOPBACK] = {
                                          .baud      = SPI_BAUD_DIV16,
                                          .channel   = SPI_CH_1,
                                          .role      = SPI_ROLE_MASTER,
                                          .mode      = SPI_MODE_0,
                                          .frame     = SPI_FRAME_8BIT,
                                          .bitOrder  = SPI_MSB_FIRST,
                                          .nss       = SPI_NSS_SOFTWARE,
                                          .direction = SPI_DIR_FULL_DUPLEX,
                                          .format    = SPI_FORMAT_MOTOROLA,
                                          .crc       = SPI_CRC_DISABLED,
                                          .sckPin =
                                              {
                                                  .port = GPIO_PORTB,
                                                  .pin  = GPIO_PIN3,
                                              },
                                          .misoPin =
                                              {
                                                  .port = GPIO_PORTB,
                                                  .pin  = GPIO_PIN4,
                                              },
                                          .mosiPin =
                                              {
                                                  .port = GPIO_PORTB,
                                                  .pin  = GPIO_PIN5,
                                              },
                                          .crcPolynomial = 7U,
                                      }};