//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} HadesFadeEffect;

extern HadesFadeEffect g_BattleEffectSlots[];

void MagicHadesFadeOut(void) {
    HadesFadeEffect* slot;

    CompMatrix(&g_BattleWorldView, &g_MagicStageMat, &g_MagicWorldMat);
    CompMatrix(&g_MagicWorldMat, &g_MagicCauldronMat, &g_MagicCauldronWorldMat);
    if (!g_BattlePaused) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        g_BattleStageFade = 0xC00 - slot->frame * 0x180;
        if (slot->frame >= 7) {
            g_BattleStageFarColor.b = 0;
            g_BattleStageFarColor.g = 0;
            g_BattleStageFarColor.r = 0;
            slot->state = -1;
        }
        slot->frame++;
    }
}
