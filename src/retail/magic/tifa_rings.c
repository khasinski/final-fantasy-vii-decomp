//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define MODEL_DESC ((ModelRenderDesc*)0x1F800000)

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
    MODEL_DESC->model = g_MagicRingModelA;
    MODEL_DESC->flags = MODEL_SEMI_TRANS;
    MODEL_DESC->uvOffset = 0;
    MODEL_DESC->color = 0x80;
    MODEL_DESC->tpage = 0x20;
    MODEL_DESC->clut = 0;
    if (effect->frame >= effect->fadeStart) {
        MODEL_DESC->color = 0x80 - (0x80 / (effect->duration - effect->fadeStart)) * (effect->frame - effect->fadeStart);
    }
    g_MagicPrimBuffer = BattleModelAddPrims(MODEL_DESC, g_cDb->ot, 12, g_MagicPrimBuffer);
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
    MODEL_DESC->model = g_MagicRingModelB;
    MODEL_DESC->flags = MODEL_SEMI_TRANS;
    MODEL_DESC->uvOffset = 0;
    MODEL_DESC->color = 0x80;
    MODEL_DESC->tpage = 0x20;
    MODEL_DESC->clut = 0;
    if (effect->frame >= effect->fadeStart) {
        MODEL_DESC->color = 0x80 - (0x80 / (effect->duration - effect->fadeStart)) * (effect->frame - effect->fadeStart);
    }
    g_MagicPrimBuffer = BattleModelAddPrims(MODEL_DESC, g_cDb->ot, 12, g_MagicPrimBuffer);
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
