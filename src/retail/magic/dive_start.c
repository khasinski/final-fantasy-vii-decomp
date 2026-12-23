//! PSYQ=3.3 CC1=2.6.3
#include "dive.h"

extern u_long g_MagicTexture[];

void MagicStart(s32 targets, s32 caster) {
    MagicDiveEffect* effect;
    SVECTOR* pos;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDives)];
    effect->caster = caster;
    effect->yaw = g_BattleModels[caster].rootRot.vy;
    pos = &g_BattleModels[caster].rootTrans;
    effect->pos.vx = pos->vx;
    effect->pos.vy = pos->vy;
    effect->pos.vz = pos->vz;
}
