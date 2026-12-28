#ifndef HLIN_CFG_H
#define HLIN_CFG_H

#include "hlin.h"

#define HLIN_MASTER_FRAME_COUNT (2U)
#define HLIN_SLAVE_FRAME_COUNT  (2U)

extern const HLIN_frameCfg_t HLIN_masterFrames[HLIN_MASTER_FRAME_COUNT];
extern const HLIN_frameCfg_t HLIN_slaveFrames[HLIN_SLAVE_FRAME_COUNT];

#endif /* HLIN_CFG_H */