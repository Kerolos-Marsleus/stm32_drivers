#include "uart_cfg.h"
#include "uart.h"

const UART_cfg_t UART_cfg[UART_COUNT] = {
    [UART_LIN_MASTER] =
        {
            .channel      = UART_CH_1,
            .baudRate     = 19200U,
            .wordLength   = UART_WORD_8BIT,
            .parity       = UART_PARITY_NONE,
            .stopBits     = UART_STOP_1,
            .direction    = UART_DIR_TX_RX,
            .oversampling = UART_OVERSAMPLING_16,
            .txPin        = {.port = GPIO_PORTA, .pin = GPIO_PIN9},
            .rxPin        = {.port = GPIO_PORTA, .pin = GPIO_PIN10},
        },
    [UART_LIN_SLAVE] =
        {
            .channel      = UART_CH_2,
            .baudRate     = 19200U,
            .wordLength   = UART_WORD_8BIT,
            .parity       = UART_PARITY_NONE,
            .stopBits     = UART_STOP_1,
            .direction    = UART_DIR_TX_RX,
            .oversampling = UART_OVERSAMPLING_16,
            .txPin        = {.port = GPIO_PORTA, .pin = GPIO_PIN2},
            .rxPin        = {.port = GPIO_PORTA, .pin = GPIO_PIN3},
        },
};