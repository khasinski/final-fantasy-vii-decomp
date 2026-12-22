//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

#ifndef MAGIC_PAGE_STRIDE
#define MAGIC_PAGE_STRIDE 0xC000
#endif

// The effect slot holds the page index independently of the display buffer.
typedef struct {
    s16 startFrame;
    s16 page;
    u8 pad[28];
} MagicPageEffect;

extern MagicPageEffect g_BattleEffectSlots[];
extern u8 g_MagicPages[2][MAGIC_PAGE_STRIDE];
extern void* g_MagicPrimBuffer;

void MagicFlipPage(void) {
    MagicPageEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicPrimBuffer = g_MagicPages[effect->page];
    effect->page ^= 1;
    if (g_BattleEffectCount < 2) {
        effect->startFrame = EFFECT_DONE;
    }
}
