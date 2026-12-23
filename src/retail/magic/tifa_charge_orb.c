//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct TifaChargeOrbSlot {
    s16 state;
    s16 frame;
    s16 pad4[4];
    s16 scale;
    s16 step;
    s16 angle;
    s16 pad12[7];
} TifaChargeOrbSlot;

extern TifaChargeOrbSlot g_BattleEffectSlots[];
extern SVECTOR g_MagicTifaChargePos;
extern MATRIX* BattleSetBillboardMatrix(SVECTOR* pos, s32 scale, s32 zOff);
extern void MagicTifaDrawOrb2(void* scratch, s32 sides, u32 c0, u32 c1);

void MagicTifaChargeOrb(void) {
    TifaChargeOrbSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 p;
    u32 base0;
    u32 out0;
    u32 base1;
    u32 out1;

    if (slot->frame < 12) {
        if (g_BattlePaused == 0) {
            slot->frame++;
        }
        return;
    }

    if (slot->frame < 84) {
        p = 0;
    } else {
        p = (slot->frame - 84) << 10;
    }

    base0 = 0x00108888;
    base1 = 0x00000404;
    SetFarColor(0, 0, 0);
    DpqColor((CVECTOR*)&base0, p, (CVECTOR*)&out0);
    DpqColor((CVECTOR*)&base1, p, (CVECTOR*)&out1);

    BattleSetBillboardMatrix(&g_MagicTifaChargePos, slot->scale, -(slot->scale >> 4));
    MagicTifaDrawOrb2((void*)0x1F800000, 0x20, out0, out1);

    if (slot->frame >= 88) {
        slot->state = -1;
    }

    if (g_BattlePaused == 0) {
        if (slot->frame < 18) {
            slot->scale += slot->step;
        } else if (slot->frame < 68) {
            slot->scale += (rsin(slot->angle) * 240) >> 12;
            slot->angle += 380;
        } else {
            slot->scale -= slot->scale >> 3;
            if (slot->scale < 0) {
                slot->scale = 0;
            }
        }
        slot->frame++;
    }
}
