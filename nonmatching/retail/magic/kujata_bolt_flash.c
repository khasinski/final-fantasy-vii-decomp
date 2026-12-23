//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[4];
    s16 scale;
    s16 pad16[5];
} KujataBoltFlashEffect;

extern KujataBoltFlashEffect g_BattleEffectSlots[];

void MagicDrawBoltFlash(void) {
    KujataBoltFlashEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 scale;

    if (frame < 2) {
        scale = (slot->scale * ((frame << 12) / 2)) >> 12;
        g_MagicBoltFlashModel.color = 0;
    } else {
        frame -= 2;
        if (frame < 4) {
            g_MagicBoltFlashModel.color = (frame << 12) / 4;
            scale = slot->scale;
        } else {
            slot->state = -1;
            return;
        }
    }

    MagicSetBillboardAt(&slot->pos, (s16)scale, 0);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicBoltFlashModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
