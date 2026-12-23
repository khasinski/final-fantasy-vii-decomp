//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} HadesFadeEffect;

extern HadesFadeEffect g_BattleEffectSlots[];
extern CVECTOR g_MagicStageFarColor;
extern s16 g_BattleSennkokuCandidateMask;

// The original has the level in a structure: the compiler does not move loads from the slots before a store to it.
typedef struct {
    s16 level;
} HadesStageFade;

#define STAGE_FADE (((HadesStageFade*)&g_BattleStageFade)->level)

#define FADE_FRAMES 7
#define FADE_STEP 0x180

// Darkens the stage towards the colour of the effect.
void MagicFadeStageOut(void) {
    HadesFadeEffect* slot;
    s32 fade;

    if (!g_BattlePaused) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        if (slot->frame == 0) {
            g_BattleStageFarColor = g_MagicStageFarColor;
        }
        fade = slot->frame * FADE_STEP;
        STAGE_FADE = fade;
        g_BattleSennkokuCandidateMask = fade;
        if (slot->frame >= FADE_FRAMES) {
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}

// Brings the stage back. The world matrices of the effect are updated here, too.
void MagicFadeStageIn(void) {
    HadesFadeEffect* slot;

    CompMatrix(&g_BattleWorldView, &g_MagicStageMat, &g_MagicWorldMat);
    CompMatrix(&g_MagicWorldMat, &g_MagicCauldronMat, &g_MagicCauldronWorldMat);
    if (!g_BattlePaused) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        STAGE_FADE = (FADE_FRAMES + 1) * FADE_STEP - slot->frame * FADE_STEP;
        if (slot->frame >= FADE_FRAMES) {
            g_BattleStageFarColor.b = 0;
            g_BattleStageFarColor.g = 0;
            g_BattleStageFarColor.r = 0;
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}
