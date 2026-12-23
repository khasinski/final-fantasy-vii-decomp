//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut0HitFlashEffect;

extern Vahamut0HitFlashEffect g_BattleEffectSlots[];

// The flash in the middle of the battlefield when the blast lands.
void MagicDrawHitFlash(void) {
    Vahamut0HitFlashEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 t;

    if (frame < 5) {
        g_MagicHitFlashModel.color = 0;
    } else {
        frame -= 5;
        if (frame < 10) {
            t = (frame << 12) / 10;
            g_MagicHitFlashModel.color = t;
        } else {
            slot->state = -1;
            return;
        }
    }

    t = (slot->frame << 12) / 15;
    MagicSetBillboardAt(&g_MagicHitFlashPos, (s16)t, 0);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicHitFlashModel, &g_cDb->otFront[1], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
