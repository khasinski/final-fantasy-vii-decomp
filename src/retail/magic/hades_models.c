#include "hades.h"

#define SCRATCHPAD ((HadesDrawCtx*)0x1F800000)

typedef struct {
    s16 state;
    s16 frame;
    s16 x;
    s16 y;
    s16 z;
    s16 pad0A[7];
    s16 fade;
    s16 speed;
    s16 pad1C[2];
} HadesModelEffect;

extern HadesModelEffect g_BattleEffectSlots[];

void MagicDrawHadesFog(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    HadesModelEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    HadesDrawCtx* ctx = SCRATCHPAD;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &g_MagicFogMat);
    scale.vx = scale.vy = scale.vz = 0x1000;
    ScaleMatrix(&mat, &scale);

    ctx->model = g_MagicFogModel;
    ctx->otShift = 12;
    ctx->ot = g_cDb->ot;
    ctx->prim = g_BattlePrim;
    g_BattlePrim = MagicDrawFogModel(ctx, (slot->frame + 1) << 6);

    if (slot->frame >= 90) {
        slot->state = -1;
    }
    if (!g_BattlePaused) {
        slot->frame++;
    }
}

void MagicDrawHadesCauldron(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    HadesModelEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    HadesDrawCtx* ctx = SCRATCHPAD;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &mat);
    mat.t[0] = slot->x;
    mat.t[1] = slot->y;
    mat.t[2] = slot->z;
    scale.vx = scale.vy = scale.vz = 0x1000;
    ScaleMatrix(&mat, &scale);
    CompMatrix(&g_BattleWorldView, &mat, &mat);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);

    ctx->model = g_MagicCauldronModel;
    ctx->otShift = 12;
    ctx->ot = g_cDb->ot;
    ctx->prim = g_BattlePrim;
    g_BattlePrim = MagicDrawCauldronModel(ctx, slot->fade);

    if (slot->frame >= 40) {
        slot->state = -1;
    }
    if (!g_BattlePaused) {
        if (slot->frame < 16) {
            slot->y += slot->speed;
            slot->fade -= slot->speed;
        }
        slot->frame++;
    }
}
