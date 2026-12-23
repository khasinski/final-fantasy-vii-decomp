//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame; // of a flake: when it was made
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 growth;
    s16 pad18[4];
} MagicFreezeEffect;

extern MagicFreezeEffect g_BattleEffectSlots[];
extern s32 g_MagicTarget;
extern SVECTOR g_MagicCenter;
extern CVECTOR g_BattleStageFarColor;

void MagicSpawnFlakes(void);
void MagicDrawIce(void);
void MagicDrawFlare(void);
void MagicSpawnWaves(void);
void MagicDrawPillar(void);
void MagicSpawnRings(void);
void MagicSpawnPuffs(void);

void MagicUpdateFreeze(void) {
    MagicFreezeEffect* effect = CURRENT_EFFECT;
    MagicFreezeEffect* child;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        BattleFixedPointRampUpdateInit(0x400, 4);
        g_BattleStageFarColor.r = 0;
        g_BattleStageFarColor.g = 0;
        g_BattleStageFarColor.b = 128;
    }
    if (effect->frame == 4) {
        BattleAkaoCommand(0x21, BattlePositionToStereoPan(&g_MagicCenter), 0x1C4, 0x1C5);
        BattleEffectRegister(MagicSpawnFlakes);
    }
    if (effect->frame == 34) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawIce)];
        child->pos.vx = g_MagicCenter.vx;
        child->pos.vy = -1400;
        child->pos.vz = g_MagicCenter.vz;
    }
    if (effect->frame == 34) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlare)];
        child->pos.vx = g_MagicCenter.vx;
        child->pos.vy = -1400;
        child->pos.vz = g_MagicCenter.vz;
    }
    if (effect->frame == 54) {
        BattleEffectRegister(MagicSpawnWaves);
    }
    if (effect->frame == 44) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPillar)];
        child->pos.vx = g_MagicCenter.vx;
        child->pos.vy = 0;
        child->pos.vz = g_MagicCenter.vz;
    }
    if (effect->frame == 79) {
        g_BattleEffectSlots[BattleEffectRegister(MagicSpawnRings)].pos = effect->pos;
    }
    if (effect->frame == 39) {
        g_BattleEffectSlots[BattleEffectRegister(MagicSpawnPuffs)].pos = effect->pos;
    }
    if (effect->frame == 79) {
        BattleQueueTargetImpact(g_MagicTarget);
    }
    if (effect->frame == 94) {
        BattleFixedPointRampUpdateInit(0, 4);
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicAttachTarget(s32 target, s32 caster) {
    MagicFreezeEffect* effect;

    g_MagicTarget = target;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateFreeze)];
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &g_MagicCenter);
    effect->pos = g_MagicCenter;
}
