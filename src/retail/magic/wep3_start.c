//! PSYQ=3.3 CC1=2.7.2
#include "wep3.h"

extern s32 g_MagicTargets;
extern s32 g_MagicTarget;
extern MagicWeaponEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicBegin(void) {
    SVECTOR unused;

    g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdate)].delay = 0;
    BattleEntityGetCenter(g_MagicTargets, &g_MagicSourcePos);
}

void MagicStart(s32 targets, s32 target) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBegin);
    g_MagicTargets = targets;
    g_MagicTarget = target;
}
