//! PSYQ=3.3 CC1=2.6.3
#include "beata.h"

// Two walls of wind turn around the targets while sparks fly along with them.
#define WIND_MODEL ((ModelRenderDesc*)0x1F800000)

extern s32 g_MagicWallModel[];
extern s32 g_MagicCoreModel[];

void MagicDrawWall(void) {
    MagicAeroEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    s16 size;
    s16 level;

    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    size = effect->size;
    scale.vy = scale.vz = size;
    scale.vz = scale.vx = size / 3 + size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    level = 0x80;
    WIND_MODEL->model = g_MagicWallModel;
    WIND_MODEL->flags = MODEL_SEMI_TRANS;
    WIND_MODEL->uvOffset = 0;
    WIND_MODEL->color = level;
    WIND_MODEL->tpage = 0x20;
    WIND_MODEL->clut = 0;
    if (effect->frame >= 42) {
        WIND_MODEL->color = level - (effect->frame - 42) * 16;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(WIND_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 50) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->angle += effect->spin;
        effect->frame++;
    }
}

void MagicDrawCore(void) {
    MagicAeroEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    s16 size;
    s16 level;

    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    size = effect->size;
    scale.vy = scale.vz = size;
    scale.vz = scale.vx = size / 3 + size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    level = 0x80;
    WIND_MODEL->model = g_MagicCoreModel;
    WIND_MODEL->flags = MODEL_SEMI_TRANS;
    WIND_MODEL->uvOffset = 0;
    WIND_MODEL->color = level;
    WIND_MODEL->tpage = 0x20;
    WIND_MODEL->clut = 0;
    if (effect->frame >= 42) {
        WIND_MODEL->color = level - (effect->frame - 42) * 16;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(WIND_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 50) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->angle += effect->spin;
        effect->frame++;
    }
}
