//! PSYQ=3.3 CC1=2.6.3
#include "brizag.h"

extern MagicIceEffect g_BattleEffectSlots[];

#define ICE_MODEL ((ModelRenderDesc*)0x1F800000)

// The ice fades in as a whole; from FALL_FRAME or BURST_FRAME on its pieces are drawn.
#define FALL_FADE_FRAMES 8
#define FALL_FRAME 11
#define BURST_FADE_FRAMES 2
#define BURST_FRAME 2
#define FALL_HIT_FRAME 15
#define FALL_FRAMES 33
#define BURST_HIT_FRAME 8
#define BURST_FRAMES 34
#define BRIGHTEN_FRAME 23 // of the stage

#define PLACE_ICE()                                                                                                    \
    angles.vx = 0;                                                                                                     \
    angles.vy = 0;                                                                                                     \
    angles.vz = 0;                                                                                                     \
    RotMatrix(&angles, &matrix);                                                                                       \
    matrix.t[0] = effect->pos.vx;                                                                                      \
    matrix.t[1] = effect->pos.vy;                                                                                      \
    matrix.t[2] = effect->pos.vz;                                                                                      \
    scale.vx = scale.vy = scale.vz = effect->scale;                                                                    \
    ScaleMatrix(&matrix, &scale);                                                                                      \
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);                                                                \
    SetRotMatrix(&matrix);                                                                                             \
    SetTransMatrix(&matrix)

#define DRAW_WHOLE_ICE(level)                                                                                          \
    ICE_MODEL->color = (level);                                                                                        \
    ICE_MODEL->model = g_MagicIce;                                                                                     \
    ICE_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;                                                             \
    ICE_MODEL->uvOffset = 0;                                                                                           \
    ICE_MODEL->tpage = BLEND_ADD;                                                                                      \
    ICE_MODEL->clut = 0;                                                                                               \
    g_MagicPrimBuffer = BattleModelAddPrims(ICE_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer)

#define HIT_TARGETS()                                                                                                  \
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {                                                                           \
        if ((1 << i) & g_MagicTargets) {                                                                               \
            BattleQueueTargetImpact(i);                                                                                \
        }                                                                                                              \
    }

// Comes apart from the top down: the pieces rise and fade.
void MagicDrawFallingIce(void) {
    SVECTOR angles;
    MATRIX matrix;
    VECTOR scale;
    MagicIceEffect* effect = CURRENT_EFFECT;
    s16 level;
    s32 i;

    SetFarColor(0, 0, 0);
    if (effect->frame < FALL_FRAME) {
        PLACE_ICE();
        if (effect->frame < FALL_FADE_FRAMES) {
            level = 0x1000 - effect->frame * (0x1000 / FALL_FADE_FRAMES);
            if (level < 0) {
                level = 0;
            }
        } else {
            level = 0;
        }
        DRAW_WHOLE_ICE(level);
    } else {
        ICE_WORK->model = g_MagicIce;
        ICE_WORK->otLen = 12;
        ICE_WORK->age = 3;
        ICE_WORK->ot = g_cDb->ot;
        ICE_WORK->prim = g_MagicPrimBuffer;
        ICE_WORK->view = g_BattleWorldView.m;
        ICE_WORK->scale.vx = ICE_WORK->scale.vy = ICE_WORK->scale.vz = effect->scale;
        ICE_WORK->pos = effect->pos;
        g_MagicPrimBuffer = MagicAddFalling(ICE_WORK, effect->frame - 5);
    }
    if (effect->frame < BRIGHTEN_FRAME) {
        level = 0x800;
    } else {
        level = 0x800 - (effect->frame - BRIGHTEN_FRAME) * 204;
        if (level < 0) {
            level = 0;
        }
    }
    if (effect->frame >= FALL_FRAMES) {
        level = 0;
        effect->startFrame = EFFECT_DONE;
    }
    g_BattleStageTint.level = level;
    if (!g_BattlePaused) {
        if (effect->frame == FALL_HIT_FRAME) {
            HIT_TARGETS();
        }
        effect->frame++;
    }
}

// Bursts in all directions.
void MagicDrawBurstingIce(void) {
    SVECTOR angles;
    MATRIX matrix;
    VECTOR scale;
    MagicIceEffect* effect = CURRENT_EFFECT;
    s16 level;
    s32 i;

    SetFarColor(0, 0, 0);
    if (effect->frame < BURST_FRAME) {
        PLACE_ICE();
        if (effect->frame < BURST_FADE_FRAMES) {
            level = 0x1000 - effect->frame * (0x1000 / BURST_FADE_FRAMES);
            if (level < 0) {
                level = 0;
            }
        } else {
            level = 0;
        }
        DRAW_WHOLE_ICE(level);
    } else {
        ICE_WORK->model = g_MagicIce;
        ICE_WORK->otLen = 12;
        ICE_WORK->ot = g_cDb->ot;
        ICE_WORK->prim = g_MagicPrimBuffer;
        ICE_WORK->view = g_BattleWorldView.m;
        ICE_WORK->scale.vx = ICE_WORK->scale.vy = ICE_WORK->scale.vz = effect->scale;
        ICE_WORK->pos = effect->pos;
        g_MagicPrimBuffer = MagicAddBurst(ICE_WORK, effect->frame - BURST_FRAME);
    }
    if (effect->frame < BRIGHTEN_FRAME) {
        level = 0x800;
    } else {
        level = 0x800 - (effect->frame - BRIGHTEN_FRAME) * 204;
        if (level < 0) {
            level = 0;
        }
    }
    if (effect->frame >= BURST_FRAMES) {
        level = 0;
        effect->startFrame = EFFECT_DONE;
    }
    g_BattleStageTint.level = level;
    if (!g_BattlePaused) {
        if (effect->frame == BURST_HIT_FRAME) {
            HIT_TARGETS();
        }
        effect->frame++;
    }
}
