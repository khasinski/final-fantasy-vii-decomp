//! PSYQ=3.3 CC1=2.6.3

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 page;
    u8 pad[28];
} MagicPageEffect;

extern MagicPageEffect g_BattleEffectSlots[];
extern u8 g_MagicPages[2][0xE000];

void MagicFlipPage(void) {
    MagicPageEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicPrimBuffer = g_MagicPages[effect->page];
    if (g_BattleEffectCount < 2) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->page ^= 1;
}
