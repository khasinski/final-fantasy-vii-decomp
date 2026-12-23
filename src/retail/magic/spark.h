#ifndef MAGIC_SPARK_H
#define MAGIC_SPARK_H

#include "effect.h"

#define TARGET_COUNT 10

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;      // pad: speed
    SVECTOR velocity; // vx: angle
    s32 pad14;
    s16 size;
    s16 growth;
    s16 step;
    s16 pad1E;
} MagicSparkEffect;

// How a target shakes.
typedef struct {
    s16 phase;
    s16 pad2[2];
    s16 count;
} MagicShake;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define SPARK_MODEL ((ModelRenderDesc*)0x1F800000)

extern MagicSparkEffect g_BattleEffectSlots[];
extern s32 g_MagicTargets;
extern s32 g_MagicSource;
extern SVECTOR g_MagicSourcePos; // pad: its radius
extern SVECTOR g_BattleCameraPos;

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);
void MagicSelectPage(void);
void MagicDrawFlash(void);
void MagicDrawGlow(void);
void MagicDrawThread(void);
void MagicDrawBeam(void);

#endif
