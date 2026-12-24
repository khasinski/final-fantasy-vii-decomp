//! PSYQ=3.3 CC1=2.6.3
#include "beata.h"

// Two walls of wind turn around the targets while sparks fly along with them.
#define WIND_FRAMES 50
#define WIND_FADE_FRAME 42

extern s32 g_MagicWallModel[];
extern s32 g_MagicCoreModel[];

// Draws a part of the whirl in the matrix that is set, turns it and fades it out at the end.
static inline void DrawWind(MagicAeroEffect* effect, s32* model) {
    s16 level;

    level = 0x80;
    SCRATCH_MODEL->model = model;
    SCRATCH_MODEL->flags = MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = level;
    SCRATCH_MODEL->tpage = BLEND_ADD;
    SCRATCH_MODEL->clut = 0;
    if (effect->frame >= WIND_FADE_FRAME) {
        SCRATCH_MODEL->color = level - (effect->frame - WIND_FADE_FRAME) * 16;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= WIND_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->angle += effect->spin;
        effect->frame++;
    }
}

// The outer wall.
void MagicDrawWall(void) {
    MagicAeroEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    s16 size;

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
    DrawWind(effect, g_MagicWallModel);
}

// The inner one, the same with another model.
void MagicDrawCore(void) {
    MagicAeroEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    s16 size;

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
    DrawWind(effect, g_MagicCoreModel);
}
