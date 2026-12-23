#ifndef MAGIC_POINT_TRAIL_H
#define MAGIC_POINT_TRAIL_H

#include "effect.h"

#define TRAIL_LENGTH 24

// The latest points of something that moves (wpsi, sldfang).
typedef struct {
    s32 write;
    s32 read;
    s32 count;
    SVECTOR* points[TRAIL_LENGTH];
} MagicTrail;

void MagicTrailPush(MagicTrail* trail, SVECTOR* point);

#endif
