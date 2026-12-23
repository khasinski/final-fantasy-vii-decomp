//! PSYQ=3.3 CC1=2.6.3
#include "hiwind.h"

extern u_long g_MagicTexture[];
extern s16 g_MagicTargets;
extern SVECTOR g_MagicTargetPos;
extern s8 g_BattleMenuLocked;

void MagicStart(s32 targets, s32 caster) {
    MagicBombEffect* effect;
    SVECTOR* pos;
    SVECTOR* first;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRaid)];
    BattleEntityGetCenter(targets, &g_MagicTargetPos);
    first = &g_BattleModels->rootTrans;
    pos = (SVECTOR*)((u8*)first + caster * sizeof(BattleModel));
    effect->pos.vx = pos->vx;
    effect->pos.vy = pos->vy;
    effect->pos.vz = pos->vz;
    effect->pos.vy = -4000;
    g_BattleMenuLocked = 1;
}
