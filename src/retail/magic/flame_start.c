//! PSYQ=3.3 CC1=2.6.3
#include "flame.h"

extern u_long g_MagicTexture[];

void MagicStartRight(s32 targets, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 0, MagicAttachRight);
}

void MagicStartLeft(s32 targets, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 0, MagicAttachLeft);
}

void MagicStartBoth(s32 targets, s32 caster) {
    SVECTOR direction;
    SVECTOR pos;
    MagicStreamEffect* effect;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &direction);
    direction.vy = -500;
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0], &pos);
    direction.vx -= pos.vx;
    direction.vy -= pos.vy;
    direction.vz -= pos.vz;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBoth)];
    effect->startFrame = caster;
    effect->direction = direction;
    effect->angle = 0x200;
    effect->turn = -56;
}

void MagicStartMuzzles(s32 targets, s32 caster) {
    SVECTOR direction;
    SVECTOR pos;
    MagicStreamEffect* effect;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &direction);
    direction.vy = -500;
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0], &pos);
    direction.vx -= pos.vx;
    direction.vy -= pos.vy;
    direction.vz -= pos.vz;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateMuzzles)];
    effect->startFrame = caster;
    effect->direction = direction;
    effect->angle = 0x200;
    effect->turn = -56;
}
