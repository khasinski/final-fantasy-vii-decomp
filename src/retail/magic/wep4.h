#ifndef RETAIL_MAGIC_WEP4_H
#define RETAIL_MAGIC_WEP4_H

#include "effect.h"

#define ROCK_KINDS 3
#define SPRAY_COUNT 4
#define SPRAY_SIZE 100

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of anything that turns, vx and vz: angles. Of a thrown target, pad: its height
    s16 size;         // of a thrown target: turn about X
    s16 speed;        // of a rock: turn about X. Of a thrown target: turn about Z
    s16 kind;         // of a rock: the model, of a pillar: when it narrows, of a geyser: height, of a target: fall
    s16 change;       // of a rock: turn about Z, else of the size, height or fall
    s16 index;        // of a spray and of a thrown target: which one, of a rock and of a geyser: frames, see there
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

extern MagicEruptionEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicTargetPos;
extern SVECTOR g_MagicCasterPos;
extern s32 g_MagicCaster;
extern s32 g_MagicTargets[NUM_BATTLE_ACTOR];
extern s32 g_MagicTargetCount;
extern s32* g_MagicRockModels[ROCK_KINDS];
extern s32 g_MagicRockSizes[ROCK_KINDS];  // of the models
extern s32 g_MagicRockScales[ROCK_KINDS]; // as they should look
extern u8 g_BattleMenuLocked;

void MagicSelectPage(void);
void MagicThrowTarget(void);
void MagicDrawRock(void);
void MagicDrawGeyser(void);
void MagicDrawGreenPillar(void);
void MagicDrawBluePillar(void);
void MagicDrawWhitePillar(void);
void MagicSprayLeft(void);
void MagicSprayRight(void);
void MagicSprayGround(void);

#endif
