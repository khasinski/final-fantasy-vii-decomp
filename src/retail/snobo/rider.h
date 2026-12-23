#ifndef RETAIL_SNOW_RIDER_H
#define RETAIL_SNOW_RIDER_H

#include "tile.h"
#include "yaw.h"

#define SNOW_PAD_SHARP (SNOW_PAD_L1 | SNOW_PAD_R1)
#define SNOW_PAD_JUMP SNOW_PAD_CROSS
#define SNOW_PAD_BRAKE (SNOW_PAD_DOWN | SNOW_PAD_SQUARE)

extern u8 g_SnowSurfaceType;
extern u8 g_SnowBranch;     // which way the script of the rider goes on
extern u8 g_SnowScriptFlag; // set by the script, for the code of the state

void SnowRunScript(void);
void SnowAlignYawToVel(SnowRider* rider);

#endif
