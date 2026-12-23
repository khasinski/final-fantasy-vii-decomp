//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 scale;
    s16 velY;
    s16 scaleY;
    s16 accelY;
    s16 spriteScale;
    s16 pad16;
    s16 duration;
    s16 fadeStart;
    s16 endFrame;
    s16 delay;
} TifaRingEffect;

extern TifaRingEffect g_BattleEffectSlots[];
extern s32 g_MagicRingModelA[];
extern s32 g_MagicRingModelB[];

void MagicDrawRingExpand(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    TifaRingEffect* effect = CURRENT_EFFECT;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &mat);
    mat.t[0] = effect->pos.vx;
    mat.t[1] = effect->pos.vy;
    mat.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&mat, &scale);
    CompMatrix(&g_BattleWorldView.m, &mat, &mat);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);
    SET_MODEL_DESC(g_MagicRingModelA, MODEL_SEMI_TRANS, 0x80, 0x20, 0);
    if (effect->frame >= effect->fadeStart) {
        SCRATCH_MODEL->color = 0x80 - FADE_PROGRESS(effect, 0x80);
    }
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->scale += effect->velY;
        effect->velY -= effect->velY >> 3;
        effect->frame++;
    }
}

void MagicDrawDomeExpand(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    TifaRingEffect* effect = CURRENT_EFFECT;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &mat);
    mat.t[0] = effect->pos.vx;
    mat.t[1] = effect->pos.vy;
    mat.t[2] = effect->pos.vz;
    scale.vx = scale.vz = effect->scale;
    scale.vy = effect->scaleY;
    ScaleMatrix(&mat, &scale);
    CompMatrix(&g_BattleWorldView.m, &mat, &mat);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);
    SET_MODEL_DESC(g_MagicRingModelB, MODEL_SEMI_TRANS, 0x80, 0x20, 0);
    if (effect->frame >= effect->fadeStart) {
        SCRATCH_MODEL->color = 0x80 - FADE_PROGRESS(effect, 0x80);
    }
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->scale += effect->velY;
        effect->velY -= effect->velY >> 3;
        effect->scaleY += effect->accelY;
        effect->frame++;
    }
}
