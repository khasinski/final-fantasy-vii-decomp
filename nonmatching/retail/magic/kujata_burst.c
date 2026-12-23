//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct KujataBurstSlot {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 padC[10];
} KujataBurstSlot;

extern KujataBurstSlot g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern ModelRenderDesc g_MagicKujataBurstDesc;

extern void MagicKujataSetBillboard(SVECTOR* pos, s32 scale, s32 zOff);

void MagicKujataBurstTick(void) {
    KujataBurstSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s16 scale;
    s16 fade;

    if (frame < 5) {
        scale = 0x800 + ((((frame << 12) / 5) * 0x5800) >> 12);
        fade = 0;
    } else {
        frame -= 5;
        if (frame < 5) {
            fade = (frame << 12) / 5;
            scale = 0x6000;
        } else {
            slot->state = -1;
            return;
        }
    }

    SetFarColor(0, 0, 0);
    g_MagicKujataBurstDesc.color = fade;
    MagicKujataSetBillboard(&slot->pos, scale, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicKujataBurstDesc, &g_cDb->otFront[1], 0, g_BattlePrim);

    if (g_BattlePaused == 0) {
        slot->frame++;
    }
}
