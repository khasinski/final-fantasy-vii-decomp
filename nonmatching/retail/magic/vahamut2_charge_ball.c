//! PSYQ=3.3 CC1=2.6.3
#include "vahamut2.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut2ChargeEffect;

extern Vahamut2ChargeEffect g_BattleEffectSlots[];

void MagicDrawChargeBall(void) {
    Vahamut2ChargeEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 scale;

    if (frame < 37) {
        scale = (((frame << 12) / 37) * 0x800) >> 12;
    } else {
        frame -= 37;
        if (frame < 10) {
            scale = ((((frame << 12) / 10) * 0x1800) >> 12) + 0x800;
        } else {
            frame -= 10;
            if (frame < 15) {
                scale = (-(((frame << 12) / 15) * 0x1800) >> 12) + 0x2000;
            } else {
                slot->state = -1;
                return;
            }
        }
    }

    MagicSetBillboardAt(&g_MagicChargePos, (s16)scale, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicChargeModel, &g_cDb->otFront[1], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
