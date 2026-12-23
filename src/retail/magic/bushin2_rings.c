//! PSYQ=3.3 CC1=2.6.3
#include "bushin2.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 div;
    s16 pad16;
    s16 baseScale;
    s16 pct;
    s16 pad1C[2];
} Bushin2RingEffect;

extern Bushin2RingEffect g_BattleEffectSlots[];

void MagicDrawBushinRingA(void) {
    Bushin2RingEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX local;
    MATRIX view;
    VECTOR scale;
    s32 s;

    RotMatrix(&slot->rot, &local);
    s = (slot->baseScale * slot->pct) / 100;
    scale.vx = scale.vy = scale.vz = s;
    ScaleMatrix(&local, &scale);
    local.t[0] = slot->pos.vx;
    local.t[1] = slot->pos.vy;
    local.t[2] = slot->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &local, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicRingModelA.color = slot->frame * 409;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRingModelA, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        slot->pct += (100 - slot->pct) / slot->div;
        if (++slot->frame == 10) {
            slot->state = -1;
        }
    }
}

void MagicDrawBushinRingB(void) {
    Bushin2RingEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX local;
    MATRIX view;
    VECTOR scale;
    s32 s;

    RotMatrix(&slot->rot, &local);
    s = (slot->baseScale * slot->pct) / 150;
    scale.vx = scale.vy = scale.vz = s;
    ScaleMatrix(&local, &scale);
    local.t[0] = slot->pos.vx;
    local.t[1] = slot->pos.vy;
    local.t[2] = slot->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &local, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicRingModelB.color = slot->frame * 273;
    g_BattlePrim = BattleModelAddPrims(&g_MagicRingModelB, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->pct += (150 - slot->pct) / slot->div;
        if (++slot->frame == 15) {
            slot->state = -1;
        }
    }
}

void MagicDrawBushinBeam(void) {
    Bushin2RingEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX local;
    MATRIX view;

    BattleMatrixFromDirection(&slot->rot, &local);
    g_MagicBeamScale.vz = (rsin(slot->frame * 204) * slot->baseScale) >> 12;
    ScaleMatrix(&local, &g_MagicBeamScale);
    local.t[0] = slot->pos.vx;
    local.t[1] = slot->pos.vy;
    local.t[2] = slot->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &local, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeamModel, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        slot->pos.vx += slot->rot.vx;
        slot->pos.vy += slot->rot.vy;
        slot->pos.vz += slot->rot.vz;
        if (++slot->frame == 10) {
            slot->state = -1;
        }
    }
}
