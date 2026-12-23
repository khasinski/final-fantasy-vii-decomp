//! PSYQ=3.3 CC1=2.6.3
#include "s_beam.h"

#define SCRATCH_MAT ((MATRIX*)0x1F800000)

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[5];
    s16 scale;
    s16 pad18[4];
} SBeamRingEffect;

extern SBeamRingEffect g_BattleEffectSlots[];

void MagicDrawBeamRing(void) {
    SBeamRingEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicRingModel.color = (slot->frame << 12) / 3;
    g_MagicRingMat.m[0][0] = g_MagicRingMat.m[1][1] = g_MagicRingMat.m[2][2] = slot->scale;
    g_MagicRingMat.t[0] = slot->pos.vx;
    g_MagicRingMat.t[1] = slot->pos.vy;
    g_MagicRingMat.t[2] = slot->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicRingMat, SCRATCH_MAT);
    SetRotMatrix(SCRATCH_MAT);
    SetTransMatrix(SCRATCH_MAT);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRingModel, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++slot->frame >= 3) {
            slot->state = -1;
        }
    }
}

void MagicSpawnBeamRings(void) {
    SBeamRingEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    SBeamRingEffect* child;

    if (!g_BattlePaused) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeamRing)];
        child->pos = slot->pos;
        child->scale = (slot->frame * 0xC00) / 13 + 0x400;
        if (slot->frame >= 11) {
            child->frame = slot->frame - 10;
        }
        slot->pos.vy -= 100;
        if (++slot->frame >= 13) {
            slot->state = -1;
        }
    }
}
