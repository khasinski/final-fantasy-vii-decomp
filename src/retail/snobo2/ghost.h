#ifndef RETAIL_SNOW_GHOST_H
#define RETAIL_SNOW_GHOST_H

#include "../snobo/run_time.h"

// One frame of a recorded run, with the high byte of every number first. The positions go without the lowest byte.
typedef struct {
    u8 x[3];
    u8 y[3];
    u8 z[3];
    u8 pitch[2]; // this and the roll come from the tilt of the rider, where only the Y changes: always 0
    u8 heading[2];
    u8 roll[2];
} SnowGhostFrame;

// The most frames that a recording holds, 15 bytes each.
#ifdef RETAIL_JP
#define SNOW_GHOST_FRAMES 8736
#else
#define SNOW_GHOST_FRAMES 7088
#endif

// The first recording is the run in progress, the others the best run of every course.
typedef struct {
    /* 0x00 */ s16 valid;
    /* 0x02 */ s16 frame;
    /* 0x04 */ s16 frameCount;
    /* 0x06 */ s16 pad06;
    /* 0x08 */ SnowGhostFrame* frames;
#ifndef RETAIL_JP // the first release keeps no times with them
    /* 0x0C */ SnowTime time;
#endif
} SnowGhost;

extern SnowGhost g_SnowGhosts[4];

void SnowSaveGhost(void);

#endif
