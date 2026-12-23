//! PSYQ=3.3 CC1=2.6.3
#include "chi.h"

extern s16 g_MagicTargets;
extern SVECTOR g_MagicCenter;
extern u_long g_MagicTexture[];

void MagicUpdateDash(void);

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &g_MagicCenter);
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDash)].caster = caster;
    g_BattleStageFarColor.b = g_BattleStageFarColor.g = 0;
    g_BattleStageFarColor.r = 0x40;
    BattleFixedPointRampUpdateInit(0x1000, 10);
}
