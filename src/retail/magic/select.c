//! PSYQ=3.3 CC1=2.6.3

#include "effect.h"

#ifndef MAGIC_PAGE_STRIDE
#define MAGIC_PAGE_STRIDE 0xC000
#endif

extern u8 g_MagicPages[2][MAGIC_PAGE_STRIDE];
extern s32* g_MagicPageTask;

// Gives the effect the page for the primitives that belongs to the display buffer in use, and ends when nothing else of
// the effect is left. flip.c does the same with a page index of its own.
void MagicSelectPage(void) {
    g_MagicPrimBuffer = g_dbIndex == 0 ? g_MagicPages[0] : g_MagicPages[1];
    if (g_BattleEffectCount < 2) {
        *g_MagicPageTask = EFFECT_DONE;
    }
}
