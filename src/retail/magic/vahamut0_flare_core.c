//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut0FlareEffect;

extern Vahamut0FlareEffect g_BattleEffectSlots[];

void MagicDrawFlareCore(void) {
    Vahamut0FlareEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 scale;

    if (frame < 10) {
        g_MagicFlareModel.color = 0;
    } else {
        frame -= 10;
        if (frame < 35) {
            g_MagicFlareModel.color = (frame << 12) / 35;
        } else {
            slot->state = -1;
            return;
        }
    }

    scale = (MagicEaseZero((slot->frame << 12) / 45, 0) * 5) >> 3;
    MagicSetBillboardAt(&g_MagicFlarePos, (s16)scale, 0);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicFlareModel, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
