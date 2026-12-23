//! PSYQ=3.3 CC1=2.6.3
#include "frog.h"

extern MATRIX g_MagicHeading;
extern u_long g_MagicTexture[];

void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* m);

void MagicAttachTarget(s32 target, s32 caster) {
    SVECTOR direction;
    MagicFrogEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePath)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->height = g_BattleModels[target].collisionRadius + 200;
    effect->target = target;
    direction.vx = effect->velocity.vx - effect->pos.vx;
    direction.vy = effect->velocity.vy - effect->pos.vy;
    direction.vz = effect->velocity.vz - effect->pos.vz;
    BattleMatrixFromDirection(&direction, &g_MagicHeading);
    BattlePlaySoundAtActor(0x62, caster, 0x40);
}

void MagicStart(s32 targets, s32 caster) {
    SVECTOR unused;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicAttachTarget);
    BattleFixedPointRampUpdateInit(0x1000, 10);
    g_BattleStageFarColor.r = 0x18;
    g_BattleStageFarColor.g = 0x10;
    g_BattleStageFarColor.b = 0;
}
