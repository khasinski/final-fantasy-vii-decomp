#ifndef RETAIL_MAGIC_VAHAMUT_H
#define RETAIL_MAGIC_VAHAMUT_H

#include "effect.h"

// The slot of every part of the effect
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 scale;
    s16 growth;
    MATRIX* matrix; // where a halo stands
    s16 pad1C[2];
} VahamutEffect;

#define SUMMON 3
#define NEW_PART(callback) (&g_BattleEffectSlots[BattleEffectRegister(callback)])
#define SCRATCH(type, offset) ((type*)(0x1F800000 + offset))

extern VahamutEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView;
extern MATRIX g_MagicPlace; // of the whole scene on the battlefield
extern SVECTOR g_MagicMouth;

s32 MagicEaseCamera(s32 progress, s32 strength);
MATRIX* MagicSetSpriteMatrix(SVECTOR* pos, s32 scale, s32 depthBias);

// Parts that the scene starts
void MagicSpawnSparks(void);
void MagicDrawSky(void);
void MagicDrawPillar(void);
void MagicDrawCharge(void);
void MagicSpawnChargeLines(void);
void MagicDrawBeam(void);
void MagicSpawnBlasts(void);
void MagicDrawWave(void);
void MagicDrawRing(void);
void MagicDrawGlow(void);

#endif
