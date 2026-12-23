//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

#ifndef CRATER_FADE_FRAMES
#define CRATER_FADE_FRAMES 15
#define CRATER_START_SCALE 2560
#define CRATER_GROWTH(frame) ((frame) * 5632 / 25)
#endif

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    u8 pad[20];
} MagicCraterEffect;

#define CRATER_VIEW ((MATRIX*)0x1F800000)

extern MagicCraterEffect g_BattleEffectSlots[];
extern void* g_MagicPrimBuffer;
extern ModelRenderDesc g_MagicCrater;
extern MATRIX g_MagicCraterMatrix;
extern s32 g_MagicCraterRingModel[];
extern s32 g_MagicCraterBlastModel[];

// The blast spreads over the ground: out of white in ten frames, then into black.
void MagicDrawCrater(void) {
    MagicCraterEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* view = CRATER_VIEW;
    s32 fade = effect->frame;

    if (fade < 10) {
        g_MagicCrater.flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        g_MagicCrater.color = -(fade * 4096) / 10 + 4096;
        SetFarColor(255, 255, 255);
    } else {
        fade -= 10;
        if (fade < 0) {
            g_MagicCrater.flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
            g_MagicCrater.color = 0;
        } else if (fade < CRATER_FADE_FRAMES) {
            g_MagicCrater.flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
            g_MagicCrater.color = fade * 4096 / CRATER_FADE_FRAMES;
            SetFarColor(0, 0, 0);
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    g_MagicCraterMatrix.m[0][0] = g_MagicCraterMatrix.m[1][1] = g_MagicCraterMatrix.m[2][2] =
        CRATER_GROWTH(effect->frame) + CRATER_START_SCALE;
    g_MagicCraterMatrix.t[0] = effect->pos.vx;
    g_MagicCraterMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicCraterMatrix, view);
    SetRotMatrix(view);
    SetTransMatrix(view);
    g_MagicCrater.model = g_MagicCraterRingModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCrater, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicCrater.model = g_MagicCraterBlastModel;
    g_MagicCrater.flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCrater, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
