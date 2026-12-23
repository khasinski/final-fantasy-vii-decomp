//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern s32 g_dbIndex;
extern s16 g_BattleEffectCount;
extern u8* g_MagicPrimBase;
extern s32* g_MagicFlipSlot;

void MagicTifaFlipPage(void) {
    g_MagicPrimBuffer = (g_dbIndex == 0) ? (g_MagicPrimBase + 0x9960) : (g_MagicPrimBase + 0x14960);

    if (g_BattleEffectCount < 2) {
        *g_MagicFlipSlot = -1;
    }
}
