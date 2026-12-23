//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos; // pad: the height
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
extern s32 g_MagicHeavenRingModel[];
extern s32 g_MagicHeavenPillarModel[];

// Final Heaven: one of three rings of light that turn above each other around the pillar.
void MagicDrawHeavenRing(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    TifaHeavenEffect* effect = CURRENT_EFFECT;

    rot.vx = 0;
    rot.vy = effect->rotY;
    rot.vz = 0;
    RotMatrix(&rot, &mat);
    mat.t[0] = effect->pos.vx;
    mat.t[1] = effect->pos.vy;
    mat.t[2] = effect->pos.vz;
    scale.vx = scale.vz = effect->scale;
    scale.vy = effect->pos.pad;
    ScaleMatrix(&mat, &scale);
    CompMatrix(&g_BattleWorldView.m, &mat, &mat);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);
    SET_MODEL_DESC(g_MagicHeavenRingModel, MODEL_DEPTH_CUE | MODEL_SEMI_TRANS, 0, 0, 0);
    if (effect->frame >= effect->fadeStart) {
        SCRATCH_MODEL->color = FADE_PROGRESS(effect, 0x1000);
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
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

// The pillar of light over the hit, a funnel.
void MagicDrawHeavenPillar(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    TifaHeavenEffect* effect = CURRENT_EFFECT;

    rot.vx = 0;
    rot.vy = effect->rotY;
    rot.vz = 0;
    PLACE_MODEL(rot, mat, scale, effect->pos, effect->scale);
    SET_MODEL_DESC(g_MagicHeavenPillarModel, MODEL_SEMI_TRANS, 0x80, BLEND_ADD, 0);
    if (effect->frame >= effect->fadeStart) {
        SCRATCH_MODEL->color = 0x80 - FADE_PROGRESS(effect, 0x80);
    }
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->scale += effect->scaleVel;
        effect->scaleVel -= effect->scaleVel / 6;
        effect->frame++;
    }
}
