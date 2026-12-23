#ifndef MAGIC_SLDFANG_CLAW_H
#define MAGIC_SLDFANG_CLAW_H

#include "sldfang_slash.h"

#define HAND_BONE 10
#define CLAW_HEIGHT -380
#define SHORT_TRAIL_LENGTH 16
#define CLAW_WORK ((MagicClawWork*)0x1F800000)

typedef struct {
    s32 width; // an angle
    s32 radius;
} MagicClawEdge;

// In the scratchpad.
typedef struct {
    s32 pad0;
    long depthCue;
    s32 depth;
    long flag;
    SVECTOR newest;
    SVECTOR oldest;
    SVECTOR middle;
    u8 pad28[8];
    SVECTOR edges[2];
    s32 points[2]; // SXY
    u8 pad48[0x48];
    s32 lastPoints[2];
    u8 pad98[0x48];
    s32 lastDepth;
    s32 color;
    s32 faded;
    s32 lastFaded;
    u8 padF0[0x10];
    SVECTOR angles;
    MATRIX turn;
    VECTOR direction;
} MagicClawWork;

extern VECTOR g_MagicClawForward;
extern MagicClawEdge g_MagicClawShape[TRAIL_LENGTH]; // from 1
extern MagicClawEdge g_MagicShortClawShape[SHORT_TRAIL_LENGTH];

void MagicProjectEdge(MagicClawWork* work, SVECTOR* left, SVECTOR* right);
void MagicAddTrailSegment(MagicClawWork* work, s32 step, s32 count);

#endif
