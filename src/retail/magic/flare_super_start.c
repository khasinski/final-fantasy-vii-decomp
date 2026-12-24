//! PSYQ=3.3 CC1=2.6.3
#include "flare_super.h"

void MagicStart(s32 targets) {
    s32 count;
    s32 i;

    START_PAGE_TASK();
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    for (i = 0, count = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((targets >> i) & 1) {
            count++;
            if (count == 1) {
                g_MagicTarget = i;
            }
        }
    }
    BattleEffectRegister(MagicUpdateVeil);
    g_BattleStageTint.color.r = g_BattleStageTint.color.g = g_BattleStageTint.color.b = 0;
    g_MagicVeil.color.cd = 0;
}
