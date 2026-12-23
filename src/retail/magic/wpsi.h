#ifndef MAGIC_WPSI_H
#define MAGIC_WPSI_H

#include "weapon_throw.h"

#ifndef TRAIL_COUNT
#define TRAIL_COUNT 2
#endif
#define TRAIL_LENGTH 24

// The latest points of something that moves.
typedef struct {
    s32 write;
    s32 read;
    s32 count;
    SVECTOR* points[TRAIL_LENGTH];
} MagicTrail;

// The ribbon turns about its trail, so two of them make a helix.
typedef struct {
    CVECTOR farColor;
    CVECTOR color;
    s32 angle;
    s32 spin;  // in one frame
    s32 twist; // from one point to the next
    s32 pad14;
    s32 height;
    s32 heightStep;
    s32 pad20;
    s32 width; // an angle, too
    s32 widthStep;
    s32 pad2C;
    s32 length;
} MagicTrailStyle;

// Scratchpad work area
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
    s32 lastPoints[2];
    s32 lastDepth;
    s32 color;
    s32 faded;
    s32 lastFaded;
    s32 height;
    s32 pad64;
    s32 width;
    s32 pad6C;
    SVECTOR angles;
    MATRIX facing;
    MATRIX roll;
    VECTOR direction;
    VECTOR axis;
} MagicTrailWork;

#define TRAIL_WORK ((MagicTrailWork*)0x1F800000)

extern SVECTOR g_MagicThrowPos;
extern SVECTOR g_MagicThrowLastPos;
extern MagicTrail g_MagicTrails[TRAIL_COUNT];
extern SVECTOR g_MagicTrailPoints[TRAIL_COUNT][TRAIL_LENGTH];
extern MagicTrailStyle g_MagicTrailStyles[TRAIL_COUNT];

void MagicProjectEdge(MagicTrailWork* work, SVECTOR* left, SVECTOR* right);
void MagicClearTrails(void);
void MagicTrailPush(MagicTrail* trail, SVECTOR* point);
void MagicDrawTrail(void);
void MagicAddTrailSegment(MagicTrailWork* work, s32 step, s32 count);

#endif
