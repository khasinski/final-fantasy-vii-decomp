#ifndef MAGIC_HEIST_H
#define MAGIC_HEIST_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 tilt;
    s16 angle; // around the target
    s16 start; // the angle it started from
    s16 spin;
    s16 roll;
    s16 radius;
    s16 size; // of the shape: how far it has changed to the next one
    s16 growth;
    s16 route; // to the camera, 0 while it circles
    s16 pad1E;
} MagicHeistEffect;

#define SHAPE_VERTICES 130

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define HEIST_MODEL ((ModelRenderDesc*)0x1F800000)

extern MagicHeistEffect g_BattleEffectSlots[];
extern s32 g_MagicTargets;
extern SVECTOR g_MagicVertices[SHAPE_VERTICES]; // of the thief
extern SVECTOR g_MagicFlyShape[SHAPE_VERTICES];

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicSelectPage(void);
void MagicDrawThief(void);
void MagicUpdateShape(void);
void MagicSetShape(SVECTOR* shape);
void MagicSubShape(SVECTOR* from, SVECTOR* to, SVECTOR* change);

#endif
