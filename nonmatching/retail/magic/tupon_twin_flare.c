//! PSYQ=3.3 CC1=2.6.3
#include "tupon.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR posA;
    SVECTOR posB;
    s16 pad14[6];
} TuponTwinFlareEffect;

extern TuponTwinFlareEffect g_BattleEffectSlots[];

void MagicDrawTwinFlare(void) {
    TuponTwinFlareEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 t;
    s16 scale;

    if (frame < 3) {
        g_MagicFlareModel.color = 0;
        scale = (((frame << 12) / 3) * 0x800) >> 12;
    } else {
        frame -= 3;
        if (frame < 12) {
            t = (frame << 12) / 12;
            g_MagicFlareModel.color = t;
            scale = ((0x1000 - t) * 0x800) >> 12;
        } else {
            slot->state = -1;
            return;
        }
    }

    SetFarColor(0, 0, 0);
    MagicSetBillboardAt(&slot->posA, scale, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicFlareModel, &g_cDb->otFront[1], 0, g_BattlePrim);
    MagicSetBillboardAt(&slot->posB, scale, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicFlareModel, &g_cDb->otFront[1], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
