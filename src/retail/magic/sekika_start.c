//! PSYQ=3.3 CC1=2.6.3
#include "sekika.h"

extern MATRIX g_MagicBeamBasis;
extern u_long g_MagicTexture[];

void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* m);

void MagicAttachTarget(s32 target, s32 caster) {
    SVECTOR direction;
    MagicStoneEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePath)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
    direction.vx = effect->velocity.vx - effect->pos.vx;
    direction.vy = effect->velocity.vy - effect->pos.vy;
    direction.vz = effect->velocity.vz - effect->pos.vz;
    BattleMatrixFromDirection(&direction, &g_MagicBeamBasis);
    BattlePlaySoundAtActor(0x62, caster, 0);
}

void MagicStart(s32 targets, s32 caster) {
    SVECTOR unused;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicAttachTarget);
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    BattleFixedPointRampUpdateInit(0x1000, 10);
    BattlePlaySoundAtActor(0x62, caster, 0x40);
    MagicInitShards();
}
