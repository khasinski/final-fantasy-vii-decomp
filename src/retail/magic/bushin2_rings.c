//! PSYQ=3.3 CC1=2.6.3
#include "bushin2.h"

#define RING_A_FRAMES 10
#define RING_B_FRAMES 15
#define BEAM_FRAMES 10

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 div; // how slowly the ring grows
    s16 pad16;
    s16 baseScale;
    s16 pct; // how far it has grown
    s16 pad1C[2];
} Bushin2RingEffect;

extern Bushin2RingEffect g_BattleEffectSlots[];

// The ring around a target that is hit. Its growth slows down while it fades.
void MagicDrawBushinRingA(void) {
    Bushin2RingEffect* effect = CURRENT_EFFECT;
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
    g_MagicRingModelA.color = effect->frame * (4096 / RING_A_FRAMES);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRingModelA, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pct += (100 - effect->pct) / effect->div;
        if (++effect->frame == RING_A_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The same for the last hit: larger, and longer to see.
void MagicDrawBushinRingB(void) {
    Bushin2RingEffect* effect = CURRENT_EFFECT;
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
    g_MagicRingModelB.color = effect->frame * (4096 / RING_B_FRAMES);
    g_BattlePrim = BattleModelAddPrims(&g_MagicRingModelB, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->pct += (150 - effect->pct) / effect->div;
        if (++effect->frame == RING_B_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Flies away from the target with its length swelling and shrinking.
void MagicDrawBushinBeam(void) {
    Bushin2RingEffect* effect = CURRENT_EFFECT;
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
        if (++effect->frame == BEAM_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
