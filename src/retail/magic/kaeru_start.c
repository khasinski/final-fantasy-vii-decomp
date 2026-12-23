//! PSYQ=3.3 CC1=2.6.3
#include "kaeru.h"

extern s32 g_MagicTarget;
extern s32 g_MagicNextPuff;
extern MagicFrogEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

// Only the first target is struck.
void MagicStart(s32 targets, s32 caster) {
    s32 count;
    s32 i;

    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    for (i = 0, count = 0; i < TARGET_COUNT; i++) {
        if ((targets >> i) & 1) {
            count++;
            if (count == 1) {
                g_MagicTarget = i;
            }
        }
    }
    BattleEffectRegister(MagicBeginAnimation);
    g_MagicNextPuff = 0;
    BattleAkaoCommand(0x20, BattleEntityGetStereoPan(targets), 0x9B);
}
