//! PSYQ=3.3 CC1=2.6.3

#include "bolt.h"

extern s32 g_MagicTargets;
extern SVECTOR g_MagicTargetCenter;
extern u_long g_MagicTexture[];
extern u8 g_BattleHitActor;
extern u8 g_BattleEffectOnlyAction; // the texture is already loaded

void MagicStart(s32 targetMask, s32 caster) {
    MagicBoltEffect* effect;

    if (!g_BattleEffectOnlyAction) {
        BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    }
    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targetMask;
    BattleEntityGetCenter(targetMask, &g_MagicTargetCenter);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBolt)];
    effect->caster = caster;
    effect->target = g_BattleHitActor;
    BattleAkaoCommand(0x20, 0x40, 0x56);
}
