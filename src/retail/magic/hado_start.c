//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

#ifndef HADO_BONE
#define HADO_BONE 8 // where the caster gathers the energy
#endif

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad[5];
    s16 caster;
} MagicHadoEffect;

extern MagicHadoEffect g_BattleEffectSlots[];
extern CVECTOR g_BattleStageFarColor;
extern s16 g_MagicTargets;
extern SVECTOR g_MagicCenter;
extern MATRIX g_MagicBurstBasis;
extern u_long g_MagicTexture[];

s32 BattleEffectRegister(void (*callback)(void));
void BattleFixedPointRampUpdateInit(s32 level, s32 frames);
void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* m);
void MagicGetTargetCenter(s16 mask, SVECTOR* center);
void MagicFlipPage(void);
void MagicUpdateHado(void);

// Aim from the caster at the middle of the targets and darken the stage.
void MagicStart(s32 targetMask, s32 caster) {
    MagicHadoEffect* effect;
    VECTOR forward;
    SVECTOR direction;

    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targetMask;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateHado)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[HADO_BONE], &effect->pos);
    MagicGetTargetCenter(targetMask, &g_MagicCenter);
    forward.vx = direction.vx = g_MagicCenter.vx - effect->pos.vx;
    forward.vy = direction.vy = g_MagicCenter.vy - effect->pos.vy;
    forward.vz = direction.vz = g_MagicCenter.vz - effect->pos.vz;
    BattleMatrixFromDirection(&direction, &g_MagicBurstBasis);
    VectorNormal(&forward, &forward);
    effect->velocity.vx = (forward.vx * 600) >> 12;
    effect->velocity.vy = (forward.vy * 600) >> 12;
    effect->velocity.vz = (forward.vz * 600) >> 12;
    effect->caster = caster;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    BattleFixedPointRampUpdateInit(4096, 16);
}
