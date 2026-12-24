//! PSYQ=3.3 CC1=2.6.3
#include "queig.h"
#include "effect_prims.h"

extern s32 g_MagicWaveModel[];
extern BattleSpriteDesc g_MagicDust;
extern MATRIX g_MagicDustMatrix;

// The wave around the rock; it spreads and sinks.
void MagicDrawWave(void) {
    SVECTOR rotation;
    SVECTOR front; // unused: left over, MagicDrawDisc in mytyg.c moves its model forward by it
    MATRIX matrix;
    VECTOR scale;
    MagicBreakEffect* effect = CURRENT_EFFECT;
    s32 size;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    size = (effect->radius << 11) / ROCK_RADIUS;
    scale.vy = 0x1000 - effect->frame * 0x155;
    scale.vx = size;
    scale.vz = size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SCRATCH_MODEL->model = g_MagicWaveModel;
    SCRATCH_MODEL->flags = MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0x80;
    SCRATCH_MODEL->tpage = 0x20;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 12) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->radius += effect->growth;
        effect->frame++;
    }
}

void MagicDrawDust(void) {
    MagicBreakEffect* effect = CURRENT_EFFECT;

    g_MagicDust.u = effect->radius;
    g_MagicDustMatrix.m[0][0] = effect->growth;
    g_MagicDustMatrix.m[1][1] = effect->growth;
    BattleSetMatrixPosition(&effect->pos, -(effect->growth >> 4), &g_MagicDustMatrix);
    SetRotMatrix(&g_MagicDustMatrix);
    SetTransMatrix(&g_MagicDustMatrix);
    if (effect->frame >= 4) {
        *(s32*)&g_MagicDust.r = FT4_GREY_TRANS - (effect->frame - 4) * 0x202020;
    }
    g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicDust, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy += effect->height;
        effect->height += effect->rise;
        if (++effect->frame >= 8) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicSetRockShape(SVECTOR* shape) {
    SVECTOR* vertices = (SVECTOR*)(g_MagicRockModel + 1);
    s32 i;

    for (i = 0; i < ROCK_VERTICES; i++) {
        vertices[i] = shape[i];
    }
}

void MagicSetRockChange(SVECTOR* from, SVECTOR* to, SVECTOR* change) {
    s32 i;

    for (i = 0; i < ROCK_VERTICES; i++) {
        change[i].vx = to[i].vx - from[i].vx;
        change[i].vy = to[i].vy - from[i].vy;
        change[i].vz = to[i].vz - from[i].vz;
    }
}
