//! PSYQ=3.3 CC1=2.6.3
#include "reito.h"

#define FLIGHT_FRAMES 8
#ifdef RETAIL_JP
#define ICE_FADE 0xC00
#else
#define ICE_FADE 0xB00
#endif

extern u_long g_MagicTexture[];

void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* m);

void MagicAttachTarget(s32 target, s32 caster) {
    SVECTOR direction;
    MagicFreezeEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePath)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[6], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
    direction.vx = (effect->velocity.vx - effect->pos.vx) / FLIGHT_FRAMES;
    direction.vy = (effect->velocity.vy - effect->pos.vy) / FLIGHT_FRAMES;
    direction.vz = (effect->velocity.vz - effect->pos.vz) / FLIGHT_FRAMES;
    BattleMatrixFromDirection(&direction, &g_MagicHeading);
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicAttachTarget);
    BattlePlaySoundAtActor(0x65, caster, 0);
    MagicSortShards();
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = 0;
    g_BattleStageFarColor.b = 0x40;
    BattleFixedPointRampUpdateInit(ICE_FADE, 10);
}
