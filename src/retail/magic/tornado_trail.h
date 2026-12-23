#ifndef RETAIL_MAGIC_TORNADO_TRAIL_H
#define RETAIL_MAGIC_TORNADO_TRAIL_H

#include "tornado.h"

// Scratchpad work area
#define TRAIL_POINT ((SVECTOR*)0x1F800000)
#define TRAIL_ANGLES ((SVECTOR*)0x1F800008)

// One step along the spiral towards the center; the new position enters the ring buffer of the trail.
// A plain block: an inline function or do {} while (0) changes the registers of the loop around it.
#define STEP_TRAIL(trail, point, angles, rotation)                                                                     \
    {                                                                                                                  \
        s32 height;                                                                                                    \
        s32 radius;                                                                                                    \
        s16 next;                                                                                                      \
                                                                                                                       \
        trail->angle += 0x25000 / trail->radius;                                                                       \
        height = trail->height -= 15000 / (trail->radius - 300);                                                       \
        radius = trail->radius;                                                                                        \
        next = height >> 3 >= -109 ? radius - 100 - (height >> 4) : radius + 10;                                       \
        trail->radius = next;                                                                                          \
        if (next < 400) {                                                                                              \
            trail->radius = 400;                                                                                       \
        }                                                                                                              \
        point->vx = trail->radius;                                                                                     \
        point->vy = trail->height;                                                                                     \
        point->vz = 0;                                                                                                 \
        angles->vx = 0;                                                                                                \
        angles->vz = 0;                                                                                                \
        angles->vy = trail->angle;                                                                                     \
        RotMatrixYXZ(angles, rotation);                                                                                \
        ApplyMatrixSV(rotation, point, point);                                                                         \
        trail->points[trail->head].vx = point->vx + g_MagicCenter.vx;                                                  \
        trail->points[trail->head].vy = point->vy;                                                                     \
        trail->points[trail->head].vz = point->vz + g_MagicCenter.vz;                                                  \
        trail->head = (trail->head + 1) & (TRAIL_POINTS - 1);                                                          \
    }

#endif
