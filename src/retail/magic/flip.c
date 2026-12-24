//! PSYQ=3.3 CC1=2.6.3

#include "flip.h"

#ifndef MAGIC_PAGE_STRIDE
#define MAGIC_PAGE_STRIDE 0xC000
#endif

#ifndef MAGIC_PAGE_TASKS
#define MAGIC_PAGE_TASKS 1 // tasks that are left when the effect is over, this one included
#endif

extern u8 g_MagicPages[2][MAGIC_PAGE_STRIDE];

// Gives the effect the page for the primitives of this frame, and ends when only MAGIC_PAGE_TASKS tasks are left.
void MagicFlipPage(void) {
    MagicPageEffect* effect = CURRENT_EFFECT;

    g_MagicPrimBuffer = g_MagicPages[effect->page];
    effect->page ^= 1;
    if (g_BattleEffectCount < MAGIC_PAGE_TASKS + 1) {
#ifdef MAGIC_PAGE_FADE
        BattleFixedPointRampUpdateInit(0, MAGIC_PAGE_FADE);
#endif
        effect->startFrame = EFFECT_DONE;
    }
}
