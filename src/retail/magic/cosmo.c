//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicCosmoEffect;

extern MagicCosmoEffect g_BattleEffectSlots[];
extern s16 g_MagicFlashRed;
extern s16 g_MagicFlashGreen;
extern s16 g_MagicFlashBlue;
extern void* g_BattlePrim;

void MagicDrawFlash(void) {
    MagicCosmoEffect* effect = CURRENT_EFFECT;

    g_BattlePrim = BattleAddScreenFlash(g_MagicFlashRed, g_MagicFlashGreen, g_MagicFlashBlue);
    if (!g_BattlePaused) {
        if (effect->frame < 24) {
            g_MagicFlashGreen -= 10;
            g_MagicFlashBlue -= 10;
        }
        g_MagicFlashRed -= 4;
        if (++effect->frame == 60) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
