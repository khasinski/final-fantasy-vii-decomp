//! PSYQ=3.3 CC1=2.6.3
#include "bushin2.h"

typedef struct {
    s16 startFrame;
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
    Bushin2RingEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX local;
    MATRIX view;
    VECTOR scale;
    s32 s;

    RotMatrix(&effect->rot, &local);
    s = (effect->baseScale * effect->pct) / 100;
    scale.vx = scale.vy = scale.vz = s;
    ScaleMatrix(&local, &scale);
    local.t[0] = effect->pos.vx;
    local.t[1] = effect->pos.vy;
    local.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &local, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicRingModelA.color = effect->frame * 409;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRingModelA, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pct += (100 - effect->pct) / effect->div;
        if (++effect->frame == 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBushinRingB(void) {
    Bushin2RingEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX local;
    MATRIX view;
    VECTOR scale;
    s32 s;

    RotMatrix(&effect->rot, &local);
    s = (effect->baseScale * effect->pct) / 150;
    scale.vx = scale.vy = scale.vz = s;
    ScaleMatrix(&local, &scale);
    local.t[0] = effect->pos.vx;
    local.t[1] = effect->pos.vy;
    local.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &local, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicRingModelB.color = effect->frame * 273;
    g_BattlePrim = BattleModelAddPrims(&g_MagicRingModelB, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->pct += (150 - effect->pct) / effect->div;
        if (++effect->frame == 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBushinBeam(void) {
    Bushin2RingEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX local;
    MATRIX view;

    BattleMatrixFromDirection(&effect->rot, &local);
    g_MagicBeamScale.vz = (rsin(effect->frame * 204) * effect->baseScale) >> 12;
    ScaleMatrix(&local, &g_MagicBeamScale);
    local.t[0] = effect->pos.vx;
    local.t[1] = effect->pos.vy;
    local.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &local, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeamModel, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->rot.vx;
        effect->pos.vy += effect->rot.vy;
        effect->pos.vz += effect->rot.vz;
        if (++effect->frame == 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
