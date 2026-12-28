#include "hlin_cfg.h"

uint8_t APP_masterWindowCtrl[2]   = {0x11U, 0x22U};
uint8_t APP_masterWindowStatus[4] = {0U};

uint8_t APP_slaveWindowCtrl[2]   = {0U};
uint8_t APP_slaveWindowStatus[4] = {0x4AU, 0x55U, 0x93U, 0xE5U};

 const HLIN_frameCfg_t HLIN_masterFrames[] = {
    {
        .id       = 0x07U,
        .dir      = HLIN_DIR_PUBLISH,
        .len      = 2U,
        .checksum = HLIN_CHECKSUM_ENHANCED,
        .data     = APP_masterWindowCtrl,
    },
    {
        .id       = 0x10U,
        .dir      = HLIN_DIR_SUBSCRIBE,
        .len      = 4U,
        .checksum = HLIN_CHECKSUM_ENHANCED,
        .data     = APP_masterWindowStatus,
    },
};

 const HLIN_frameCfg_t HLIN_slaveFrames[] = {
    {
        .id       = 0x07U,
        .dir      = HLIN_DIR_SUBSCRIBE,
        .len      = 2U,
        .checksum = HLIN_CHECKSUM_ENHANCED,
        .data     = APP_slaveWindowCtrl,
    },
    {
        .id       = 0x10U,
        .dir      = HLIN_DIR_PUBLISH,
        .len      = 4U,
        .checksum = HLIN_CHECKSUM_ENHANCED,
        .data     = APP_slaveWindowStatus,
    },
};