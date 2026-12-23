//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct TifaFlashOrbSlot {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 scale;
    s16 vel;
    s16 pad10[4];
    s16 duration;
    s16 fadeStart;
    s16 pad1C[2];
} TifaFlashOrbSlot;

extern TifaFlashOrbSlot g_BattleEffectSlots[];
extern MATRIX* BattleSetBillboardMatrix(SVECTOR* pos, s32 scale, s32 zOff);
extern void MagicTifaDrawOrb(void* scratch, s32 sides, u32 c0, u32 c1);

void MagicTifaFlashOrb(void) {
    TifaFlashOrbSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* m;
    s32 p;
    u32 base0;
    u32 out0;
    u32 base1;
    u32 out1;

    m = BattleSetBillboardMatrix(&slot->pos, slot->scale, -(slot->scale >> 3));

    if (slot->frame >= slot->fadeStart) {
        p = (0x1000 / (slot->duration - slot->fadeStart)) * (slot->frame - slot->fadeStart);
    } else {
        p = 0;
    }

    base0 = 0x00785858;
    base1 = 0x00280202;
    SetFarColor(0, 0, 0);
    DpqColor((CVECTOR*)&base0, p, (CVECTOR*)&out0);
    DpqColor((CVECTOR*)&base1, p, (CVECTOR*)&out1);

    if (m->t[2] > 0) {
        MagicTifaDrawOrb((void*)0x1F800000, 0x20, out0, out1);
    }

    if (slot->frame >= slot->duration) {
        slot->state = -1;
    }

    if (g_BattlePaused == 0) {
        slot->scale += slot->vel;
        slot->vel -= slot->vel >> 2;
        slot->frame++;
    }
}
