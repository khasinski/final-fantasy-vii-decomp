//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define MODEL_DESC ((ModelRenderDesc*)0x1F800000)

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 posX;
    s16 posY;
    s16 posZ;
    s16 scaleY;
    s16 scale;
    s16 scaleVel;
    s16 rotY;
    s16 rotYVel;
    s16 pad14[2];
    s16 duration;
    s16 fadeStart;
    s16 pad1C[2];
} TifaHeavenEffect;

extern TifaHeavenEffect g_BattleEffectSlots[];
extern s32 g_MagicHeavenModelA[];
extern s32 g_MagicHeavenModelB[];

void MagicDrawHeavenPillar(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    TifaHeavenEffect* effect = CURRENT_EFFECT;

    rot.vx = 0;
    rot.vy = effect->rotY;
    rot.vz = 0;
    RotMatrix(&rot, &mat);
    mat.t[0] = effect->posX;
    mat.t[1] = effect->posY;
    mat.t[2] = effect->posZ;
    scale.vx = scale.vz = effect->scale;
    scale.vy = effect->scaleY;
    ScaleMatrix(&mat, &scale);
    CompMatrix(&g_BattleWorldView.m, &mat, &mat);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);
    MODEL_DESC->model = g_MagicHeavenModelA;
    MODEL_DESC->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    MODEL_DESC->uvOffset = 0;
    MODEL_DESC->color = 0;
    MODEL_DESC->tpage = 0;
    MODEL_DESC->clut = 0;
    if (effect->frame >= effect->fadeStart) {
        MODEL_DESC->color = (0x1000 / (effect->duration - effect->fadeStart)) * (effect->frame - effect->fadeStart);
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(MODEL_DESC, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->scale += effect->scaleVel;
        effect->scaleVel -= effect->scaleVel / 6;
        effect->rotY += effect->rotYVel;
        effect->frame++;
    }
}

void MagicDrawHeavenHalo(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    TifaHeavenEffect* effect = CURRENT_EFFECT;

    rot.vx = 0;
    rot.vy = effect->rotY;
    rot.vz = 0;
    RotMatrix(&rot, &mat);
    mat.t[0] = effect->posX;
    mat.t[1] = effect->posY;
    mat.t[2] = effect->posZ;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&mat, &scale);
    CompMatrix(&g_BattleWorldView.m, &mat, &mat);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);
    MODEL_DESC->model = g_MagicHeavenModelB;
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
        effect->scale += effect->scaleVel;
        effect->scaleVel -= effect->scaleVel / 6;
        effect->frame++;
    }
}
