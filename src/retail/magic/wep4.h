#ifndef RETAIL_MAGIC_WEP4_H
#define RETAIL_MAGIC_WEP4_H

#include "effect.h"

#define TARGET_COUNT 10
#define SPRAY_COUNT 4
#define SPRAY_SIZE 100

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of anything that turns, vx and vz: angles. Of a thrown target, pad: its height
    s16 size;         // of a thrown target: turn about X
    s16 speed;        // of a rock: turn about X. Of a thrown target: turn about Z
    s16 kind;         // of a rock: the model, of a pillar: when it narrows, of a ring: height
    s16 change;
    s16 index;
    s16 fadeFrame;
} MagicEruptionEffect;

typedef struct {
    s16 active;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14;
    s16 size;
} MagicSprayParticle;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

extern MagicEruptionEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicTargetPos;
extern SVECTOR g_MagicCasterPos;
extern s32 g_MagicCaster;
extern s32 g_MagicTargets[TARGET_COUNT];
extern s32 g_MagicTargetCount;
extern u8 g_BattleMenuLocked;

void MagicSelectPage(void);
void MagicThrowTarget(void);
void MagicDrawRock(void);
void MagicDrawRing(void);
void MagicDrawGreenPillar(void);
void MagicDrawBluePillar(void);
void MagicDrawWhitePillar(void);
void MagicSprayLeft(void);
void MagicSprayRight(void);
void MagicSprayGround(void);

#endif
