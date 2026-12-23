//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[4];
    s16 radius;
    s16 angle;
    s16 spin;
    s16 radiusStep;
    s16 reach;
    s16 reachStep;
    s16 height;
    s16 heightStep;
    s16 pad1C[2];
} HadesFogEffect;

extern HadesFogEffect g_BattleEffectSlots[];

#define SET_FOG_RADIUS(radius) g_MagicFogRadius = (s16)((radius) / 3) * 2 - 100

// The disc of the scene: it spreads over the ground, then the ground shakes, and at last it turns and sinks in.
void MagicUpdateFog(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    HadesFogEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    HadesDrawCtx* ctx = SCRATCHPAD;
    s32 frame;
    s16 radius;

    rot.vx = 0;
    rot.vy = slot->angle + 100;
    rot.vz = 0;
    RotMatrix(&rot, &g_MagicFogMat);
    mat = g_MagicFogMat;
    mat.t[0] = mat.t[1] = mat.t[2] = 0;
    scale.vx = scale.vz = 0x2000;
    scale.vy = slot->height;
    ScaleMatrix(&mat, &scale);
    CompMatrix(&g_MagicWorldMat, &g_MagicFogMat, &g_MagicFogWorldMat);
    CompMatrix(&g_MagicWorldMat, &mat, &mat);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);

    ctx->model = g_MagicFogModel;
    ctx->otShift = 12;
    ctx->ot = g_cDb->ot;
    ctx->prim = g_BattlePrim;
    g_BattlePrim = MagicDrawFogModel(ctx, slot->reach);

    if (!g_BattlePaused) {
        frame = slot->frame;
        if (frame < 2) {
            radius = slot->radius + slot->radiusStep;
            slot->radius = radius;
            SET_FOG_RADIUS(radius);
        } else if ((frame -= 2) < 12) {
            radius = slot->radius + slot->radiusStep;
            slot->reach += slot->reachStep;
            slot->radius = radius;
            SET_FOG_RADIUS(radius);
        } else if ((frame -= 12) < 8) {
            slot->reach = 1550;
            g_BattleWorldView.u.trans.vy = (slot->frame & 1) * 35;
            SET_FOG_RADIUS(slot->radius);
        } else if ((frame -= 8) < 32) {
            slot->angle += slot->spin;
            slot->spin -= slot->spin >> 3;
            g_MagicFogMat.t[1] = -(frame * 12);
            slot->height += slot->heightStep;
            g_BattleWorldView.u.trans.vy = (slot->frame & 1) * 70;
        } else if ((frame -= 32) < 34) {
            g_BattleWorldView.u.trans.vy = (slot->frame & 1) * 70;
        } else if ((frame -= 34) < 99) {
            g_BattleWorldView.u.trans.vy = 0;
        } else if (g_MagicFinished < 0) {
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}
