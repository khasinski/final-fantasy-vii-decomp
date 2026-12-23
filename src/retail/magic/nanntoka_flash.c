//! PSYQ=3.3 CC1=2.6.3
#include "nanntoka.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad4[14];
} MagicFlashEffect;

extern MagicFlashEffect g_BattleEffectSlots[];

void MagicDrawFlash(void) {
    MagicFlashEffect* effect = CURRENT_EFFECT;

    MagicAddPieces((MagicSceneWork*)0x1F800000);
    if (effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
