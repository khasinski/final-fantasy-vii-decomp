//! PSYQ=3.3 CC1=2.6.3
#include "brizag2.h"

extern MagicIceEffect g_BattleEffectSlots[];
extern s32 g_MagicPillarCount;
extern u8 g_MagicTim[];
extern MagicIceEffect* g_MagicPageTask;

void MagicSelectPage(void);
void MagicBeginAttack(void);

void MagicStart(s32 targets) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTim, 0, 0, 0);
    BattleEffectRegister(MagicBeginAttack);
    g_MagicTargets = targets;
    g_MagicPillarCount = 0;
}
