//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct KujataFlashSlot {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 padC[4];
    s16 scale;
    s16 pad16[5];
} KujataFlashSlot;

extern KujataFlashSlot g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern ModelRenderDesc g_MagicKujataFlashDesc;
extern MATRIX g_MagicKujataFlashMat;

void MagicKujataFlashQuad(void) {
    KujataFlashSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 scale;

    if (frame <= 0) {
        scale = (slot->scale * (frame << 12)) >> 12;
        g_MagicKujataFlashDesc.color = 0;
    } else {
        frame -= 1;
        if (frame < 2) {
            scale = slot->scale;
            g_MagicKujataFlashDesc.color = (frame << 12) >> 1;
        } else {
            slot->state = -1;
            return;
        }
    }

    g_MagicKujataFlashMat.m[2][2] = scale;
    g_MagicKujataFlashMat.m[1][1] = scale;
    g_MagicKujataFlashMat.m[0][0] = scale;
    g_MagicKujataFlashMat.t[0] = slot->pos.vx;
    g_MagicKujataFlashMat.t[1] = slot->pos.vy;

    SetRotMatrix(&g_MagicKujataFlashMat);
    SetTransMatrix(&g_MagicKujataFlashMat);
    SetFarColor(0, 0, 0);

    g_BattlePrim = BattleModelAddPrims(&g_MagicKujataFlashDesc, &g_cDb->otFront[1], 0, g_BattlePrim);

    if (g_BattlePaused == 0) {
        slot->frame++;
    }
}
