//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct HadesFadeSlot {
    s16 state;
    s16 frame;
    s16 pad[14];
} HadesFadeSlot;

extern HadesFadeSlot g_BattleEffectSlots[];
extern s16 g_BattleSennkokuTargetMask;
extern s16 g_BattleSennkokuCandidateMask;

extern CVECTOR g_MagicHadesFarColor;
extern MATRIX g_MagicHadesCamMat;
extern MATRIX g_MagicHadesViewMat;
extern MATRIX g_MagicHadesLocalMat;
extern MATRIX g_MagicHadesWorldMat;

void MagicHadesHoldTargetMask(void) {
    HadesFadeSlot* slot;

    g_BattleSennkokuTargetMask = 0x140;
    if (g_BattlePaused == 0) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        slot->frame++;
    }
}

void MagicHadesFadeIn(void) {
    HadesFadeSlot* slot;
    s32 fade;

    if (g_BattlePaused == 0) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        if (slot->frame == 0) {
            g_BattleStageFarColor = g_MagicHadesFarColor;
        }
        fade = slot->frame * 384;
        g_BattleStageFade = fade;
        g_BattleSennkokuCandidateMask = fade;
        if (slot->frame >= 7) {
            slot->state = -1;
        }
        slot->frame++;
    }
}

void MagicHadesFadeOut(void) {
    HadesFadeSlot* slot;

    CompMatrix(&g_BattleWorldView.m, &g_MagicHadesCamMat, &g_MagicHadesViewMat);
    CompMatrix(&g_MagicHadesViewMat, &g_MagicHadesLocalMat, &g_MagicHadesWorldMat);

    if (g_BattlePaused == 0) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        g_BattleStageFade = 0xC00 - slot->frame * 384;
        if (slot->frame >= 7) {
            g_BattleStageFarColor.b = 0;
            g_BattleStageFarColor.g = 0;
            g_BattleStageFarColor.r = 0;
            slot->state = -1;
        }
        slot->frame++;
    }
}
