//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct KujataFlareSlot {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 padC[4];
    s16 scale;
    s16 pad16[5];
} KujataFlareSlot;

extern KujataFlareSlot g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern ModelRenderDesc g_MagicKujataFlareDesc;

extern void MagicKujataSetBillboard(SVECTOR* pos, s32 scale, s32 zOff);

void MagicKujataFlareTick(void) {
    KujataFlareSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s16 scale;

    if (frame < 2) {
        scale = (slot->scale * ((frame << 12) / 2)) >> 12;
        g_MagicKujataFlareDesc.color = 0;
    } else {
        frame -= 2;
        if (frame < 4) {
            scale = slot->scale;
            g_MagicKujataFlareDesc.color = (frame << 12) / 4;
        } else {
            slot->state = -1;
            return;
        }
    }

    MagicKujataSetBillboard(&slot->pos, scale, 0);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicKujataFlareDesc, g_cDb->ot, 12, g_BattlePrim);

    if (g_BattlePaused == 0) {
        slot->frame++;
    }
}
