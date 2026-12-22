//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

#ifndef MAGIC_PAGE_STRIDE
#define MAGIC_PAGE_STRIDE 0xC000
#endif

extern u8 g_MagicPages[2][MAGIC_PAGE_STRIDE];
extern void* g_MagicPrimBuffer;
extern s32* g_MagicPageTask;

void MagicSelectPage(void) {
    g_MagicPrimBuffer = g_dbIndex == 0 ? g_MagicPages[0] : g_MagicPages[1];
    if (g_BattleEffectCount < 2) {
        *g_MagicPageTask = EFFECT_DONE;
    }
}
