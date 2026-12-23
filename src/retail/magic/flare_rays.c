//! PSYQ=3.3 CC1=2.6.3
#include "flare_spell.h"

// Frame the light of the explosion starts to go out.
#ifndef FLARE_FADE_FRAME
#define FLARE_FADE_FRAME 16
#define FLARE_TPAGE 0x20
#endif

extern s32 g_MagicRaysModel[];
extern s32 g_MagicShellModel[];
extern SpriteRenderDesc g_MagicLens;

void MagicDrawFlareRays(void) {
    MagicFlareEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;

    rotation.vx = 0;
    rotation.vy = effect->angle + effect->tilt;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    FLARE_MODEL->model = g_MagicRaysModel;
    FLARE_MODEL->flags = MODEL_SEMI_TRANS;
    FLARE_MODEL->uvOffset = 0;
    FLARE_MODEL->color = 128;
    FLARE_MODEL->tpage = FLARE_TPAGE;
    FLARE_MODEL->clut = 0;
    if (effect->frame >= FLARE_FADE_FRAME) {
        FLARE_MODEL->color -= (effect->frame - FLARE_FADE_FRAME) * 16;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(FLARE_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= FLARE_FADE_FRAME + 8) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size += effect->growth;
        if (effect->size < 0) {
            effect->size = 0x7000;
        }
        effect->angle += effect->spin;
        effect->frame++;
    }
}

void MagicDrawFlareShell(void) {
    MagicFlareEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;

    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    FLARE_MODEL->model = g_MagicShellModel;
    FLARE_MODEL->flags = MODEL_SEMI_TRANS;
    FLARE_MODEL->uvOffset = 0;
    FLARE_MODEL->color = 128;
    FLARE_MODEL->tpage = FLARE_TPAGE;
    FLARE_MODEL->clut = 0;
    if (effect->frame >= FLARE_FADE_FRAME) {
        FLARE_MODEL->color -= (effect->frame - FLARE_FADE_FRAME) * 16;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(FLARE_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= FLARE_FADE_FRAME + 8) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size += effect->growth;
        if (effect->size < 0) {
            effect->size = 0x7000;
        }
        effect->angle += effect->spin;
        effect->frame++;
    }
}

void MagicDrawFlareOuterShell(void) {
    MagicFlareEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;

    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    FLARE_MODEL->model = g_MagicShellModel;
    FLARE_MODEL->flags = MODEL_SEMI_TRANS;
    FLARE_MODEL->uvOffset = 0;
    FLARE_MODEL->color = 128;
    FLARE_MODEL->tpage = FLARE_TPAGE;
    FLARE_MODEL->clut = 0;
    if (effect->frame >= FLARE_FADE_FRAME + 2) {
        FLARE_MODEL->color -= (effect->frame - (FLARE_FADE_FRAME + 2)) * 16;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(FLARE_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= FLARE_FADE_FRAME + 2 + 8) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size += effect->growth;
        if (effect->size < 0) {
            effect->size = 0x7000;
        }
        effect->angle += effect->spin;
        effect->frame++;
    }
}

void MagicDrawFlareLens(void) {
    MagicFlareEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR unused; // the original reserves this space
    MATRIX unusedMatrix; // the original reserves this space
    VECTOR unusedScale; // the original reserves this space
    u8 level;

    BattleSetBillboardMatrix(&effect->pos, effect->size, -effect->spin);
    level = 128;
    if (effect->frame >= FLARE_FADE_FRAME) {
        level -= (effect->frame - FLARE_FADE_FRAME) * 16;
    }
    g_MagicLens.color.r = g_MagicLens.color.g = g_MagicLens.color.b = level;
    g_MagicLens.frameIndex = effect->frameIndex;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicLens, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= FLARE_FADE_FRAME + 8) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size += effect->growth;
        if (effect->size < 0) {
            effect->size = 0x7000;
        }
        if (effect->frame >= 5) {
            effect->frameIndex++;
        }
        if (effect->frameIndex >= 16) {
            effect->frameIndex = 15;
        }
        effect->frame++;
    }
}
