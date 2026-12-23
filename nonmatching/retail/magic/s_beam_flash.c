//! PSYQ=3.3 CC1=2.6.3
#include "s_beam.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[5];
    s16 scale;
    s16 pad18[4];
} SBeamFlashEffect;

extern SBeamFlashEffect g_BattleEffectSlots[];

void MagicDrawBeamFlash(void) {
    SBeamFlashEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 t = (slot->frame << 12) / 10;
    s32 s;

    g_MagicFlashModel.color = ((-t * 0x80) >> 12) + 0x80;
    s = (u32)(slot->scale * (((t * 0xE00) >> 12) + 0x200)) >> 12;
    g_MagicFlashMat.m[0][0] = g_MagicFlashMat.m[1][1] = g_MagicFlashMat.m[2][2] = s;
    g_MagicFlashMat.t[1] = 0;
    g_MagicFlashMat.t[0] = slot->pos.vx;
    g_MagicFlashMat.t[2] = slot->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicFlashMat, g_MagicFlashWork);
    SetRotMatrix(g_MagicFlashWork);
    SetTransMatrix(g_MagicFlashWork);
    g_MagicPrim = BattleModelAddPrims(&g_MagicFlashModel, &g_cDb->ot[0xFFF], 0, g_MagicPrim);
    if (!g_BattlePaused) {
        if (++slot->frame >= 10) {
            slot->state = -1;
        }
    }
}
