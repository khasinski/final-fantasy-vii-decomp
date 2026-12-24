//! PSYQ=3.3 CC1=2.6.3
#include "flare_spell.h"

// Frame the light of the explosion starts to go out.
#ifndef FLARE_FADE_FRAME
#define FLARE_FADE_FRAME 16
#define FLARE_TPAGE BLEND_ADD
#endif

extern s32 g_MagicRaysModel[];
extern s32 g_MagicShellModel[];
extern SpriteRenderDesc g_MagicBurst;

// Swells and turns, then fades.
#define FLARE_FADE_FRAMES 8
#define DRAW_FLARE_LIGHT(function, flareModel, yaw, fadeFrame)                                                         \
    void function(void) {                                                                                              \
        MagicFlareEffect* effect = CURRENT_EFFECT;                                                                     \
        SVECTOR rotation;                                                                                              \
        MATRIX matrix;                                                                                                 \
        VECTOR scale;                                                                                                  \
                                                                                                                       \
        rotation.vx = 0;                                                                                               \
        rotation.vy = yaw;                                                                                             \
        rotation.vz = 0;                                                                                               \
        RotMatrix(&rotation, &matrix);                                                                                 \
        matrix.t[0] = effect->pos.vx;                                                                                  \
        matrix.t[1] = effect->pos.vy;                                                                                  \
        matrix.t[2] = effect->pos.vz;                                                                                  \
        scale.vx = scale.vy = scale.vz = effect->size;                                                                 \
        ScaleMatrix(&matrix, &scale);                                                                                  \
        CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);                                                            \
        SetRotMatrix(&matrix);                                                                                         \
        SetTransMatrix(&matrix);                                                                                       \
        SCRATCH_MODEL->model = flareModel;                                                                             \
        SCRATCH_MODEL->flags = MODEL_SEMI_TRANS;                                                                       \
        SCRATCH_MODEL->uvOffset = 0;                                                                                   \
        SCRATCH_MODEL->color = 128;                                                                                    \
        SCRATCH_MODEL->tpage = FLARE_TPAGE;                                                                            \
        SCRATCH_MODEL->clut = 0;                                                                                       \
        if (effect->frame >= (fadeFrame)) {                                                                            \
            SCRATCH_MODEL->color -= (effect->frame - (fadeFrame)) * (128 / FLARE_FADE_FRAMES);                         \
        }                                                                                                              \
        g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);                      \
        if (effect->frame >= (fadeFrame) + FLARE_FADE_FRAMES) {                                                        \
            effect->startFrame = EFFECT_DONE;                                                                          \
        }                                                                                                              \
        if (!g_BattlePaused) {                                                                                         \
            effect->size += effect->growth;                                                                            \
            if (effect->size < 0) {                                                                                    \
                effect->size = 0x7000;                                                                                 \
            }                                                                                                          \
            effect->angle += effect->spin;                                                                             \
            effect->frame++;                                                                                           \
        }                                                                                                              \
    }

DRAW_FLARE_LIGHT(MagicDrawFlareRays, g_MagicRaysModel, effect->angle + effect->phase, FLARE_FADE_FRAME)
DRAW_FLARE_LIGHT(MagicDrawFlareShell, g_MagicShellModel, effect->angle, FLARE_FADE_FRAME)
DRAW_FLARE_LIGHT(MagicDrawFlareOuterShell, g_MagicShellModel, effect->angle, FLARE_FADE_FRAME + 2)

// A cloud of the explosion that dissolves.
void MagicDrawFlareBurst(void) {
    MagicFlareEffect* effect = CURRENT_EFFECT;
    SVECTOR unused; // the original reserves this space
    MATRIX unusedMatrix; // the original reserves this space
    VECTOR unusedScale; // the original reserves this space
    u8 level;

    BattleSetBillboardMatrix(&effect->pos, effect->size, -effect->spin);
    level = 128;
    if (effect->frame >= FLARE_FADE_FRAME) {
        level -= (effect->frame - FLARE_FADE_FRAME) * 16;
    }
    g_MagicBurst.color.r = g_MagicBurst.color.g = g_MagicBurst.color.b = level;
    g_MagicBurst.frameIndex = effect->frameIndex;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBurst, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= FLARE_FADE_FRAME + FLARE_FADE_FRAMES) {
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
