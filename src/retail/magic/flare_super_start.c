//! PSYQ=3.3 CC1=2.6.3
#include "flare_spell.h"

extern u_long g_MagicTexture[];
extern s32 g_MagicTarget;
extern CVECTOR g_MagicVeilColor;
extern s16* g_MagicPageTask;

void MagicUpdateVeil(void);

void MagicStart(s32 targets) {
    s32 count;
    s32 i;

    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)].startFrame;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    for (i = 0, count = 0; i < 10; i++) {
        if ((targets >> i) & 1) {
            count++;
            if (count == 1) {
                g_MagicTarget = i;
            }
        }
    }
    BattleEffectRegister(MagicUpdateVeil);
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    g_MagicVeilColor.cd = 0;
}
