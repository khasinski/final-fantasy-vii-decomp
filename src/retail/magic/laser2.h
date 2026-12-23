#ifndef RETAIL_MAGIC_LASER2_H
#define RETAIL_MAGIC_LASER2_H

#include "effect.h"

typedef struct {
    s16 active;
    s16 frame;
    SVECTOR p0;
    SVECTOR p1;
} Laser2Trail;

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    s16 angle;
    s16 angleSpeed;
    s16 radius;
    s16 maxRadius;
    s16 target;
    s16 pad1E;
} Laser2BeamEffect;

extern s16 g_MagicLaserDir;
extern Laser2Trail g_MagicTrails[500];
extern u8 g_MagicTimData[];

extern void MagicDrawMuzzle(void);
extern void MagicUpdateLaserBeam(void);
extern void MagicUpdateLaserMain(void);
extern void MagicUpdateLaserTrails(void);

#endif
