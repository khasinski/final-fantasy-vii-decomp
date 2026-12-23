//! PSYQ=3.3 CC1=2.6.3

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 page;
    u8 pad[28];
} MagicPageEffect;

extern MagicPageEffect g_BattleEffectSlots[];
extern void* g_MagicPageTable[2];

void MagicFlipPage(void) {
    MagicPageEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicPrimBuffer = g_MagicPageTable[effect->page];
    effect->page ^= 1;
    if (g_BattleEffectCount < 2) {
        effect->startFrame = EFFECT_DONE;
    }
}
