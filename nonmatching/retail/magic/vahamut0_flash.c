//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct Vahamut0FlashSlot {
    s16 state;
    s16 frame;
    s16 pad[14];
} Vahamut0FlashSlot;

extern Vahamut0FlashSlot g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern ModelRenderDesc g_MagicVahamut0FlashDesc;
extern SVECTOR g_MagicVahamut0FlashPos;

extern void MagicVahamut0SetBillboard(SVECTOR* pos, s32 scale, s32 zOff);

void MagicVahamut0FlashTick(void) {
    Vahamut0FlashSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;

    if (frame < 5) {
        g_MagicVahamut0FlashDesc.color = 0;
    } else {
        frame -= 5;
        if (frame < 10) {
            g_MagicVahamut0FlashDesc.color = (frame << 12) / 10;
        } else {
            slot->state = -1;
            return;
        }
    }

    MagicVahamut0SetBillboard(&g_MagicVahamut0FlashPos, (s16)((slot->frame << 12) / 15), 0);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicVahamut0FlashDesc, &g_cDb->otFront[1], 0, g_BattlePrim);

    if (g_BattlePaused == 0) {
        slot->frame++;
    }
}
