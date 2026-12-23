//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

extern TifaBlastEffect g_BattleEffectSlots[];
extern s32 g_MagicShockwaveModel[];

// A ring of light that faces the camera, grows and fades.
void MagicTifaFlashOrb(void) {
    TifaBlastEffect* effect = CURRENT_EFFECT;
    MATRIX* m;
    s32 p;
    u32 base0;
    u32 out0;
    u32 base1;
    u32 out1;

    m = BattleSetBillboardMatrix(&effect->pos, effect->scale, -(effect->scale >> 3));

    if (effect->frame >= effect->fadeStart) {
        p = FADE_PROGRESS(effect, 0x1000);
    } else {
        p = 0;
    }

    base0 = 0x00785858;
    base1 = 0x00280202;
    SetFarColor(0, 0, 0);
    DpqColor((CVECTOR*)&base0, p, (CVECTOR*)&out0);
    DpqColor((CVECTOR*)&base1, p, (CVECTOR*)&out1);

    if (m->t[2] > 0) {
        MagicDrawRingQuad(TIFA_CTX, CIRCLE_POINTS, out0, out1);
    }

    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }

    if (!g_BattlePaused) {
        effect->scale += effect->scaleVel;
        effect->scaleVel -= effect->scaleVel >> 2;
        effect->frame++;
    }
}

// A ring of air on the ground, growing at a constant speed.
void MagicDrawShockwave(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    TifaBlastEffect* effect = CURRENT_EFFECT;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    PLACE_MODEL(rot, mat, scale, effect->pos, effect->scale);
    SET_MODEL_DESC(g_MagicShockwaveModel, MODEL_DEPTH_CUE | MODEL_SEMI_TRANS, 0, 0, 0);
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
        effect->frame++;
    }
}

// The same, but it grows more and more slowly.
void MagicDrawShockwaveDamped(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    TifaBlastEffect* effect = CURRENT_EFFECT;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    PLACE_MODEL(rot, mat, scale, effect->pos, effect->scale);
    SET_MODEL_DESC(g_MagicShockwaveModel, MODEL_DEPTH_CUE | MODEL_SEMI_TRANS, 0, 0, 0);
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
        effect->scaleVel -= effect->scaleVel / effect->rotYVel;
        effect->frame++;
    }
}
