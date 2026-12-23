//! PSYQ=3.3 CC1=2.6.3
#include "seija.h"

extern s16 g_MagicTargets;
extern SVECTOR g_MagicCenter;
extern u_long g_MagicTexture[];

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &g_MagicCenter);
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSword)].caster = caster;
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = 0;
    g_BattleStageFarColor.b = 0x40;
    BattleFixedPointRampUpdateInit(0x1000, 10);
}
