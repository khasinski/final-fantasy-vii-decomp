#ifndef RETAIL_MAGIC_TIFA_TRAIL_H
#define RETAIL_MAGIC_TIFA_TRAIL_H

#include "tifa.h"

// Draws a trail of three lines of points: two edges and the middle. The effect ends when no points are left.
typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad04[10];
    s16 trail; // the first of three
    s16 duration;
    s16 pad1C[2];
} TifaTrailEffect;

#endif
