//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

#define MAGIC_PAGE_STRIDE 0xE000

extern u8* g_MagicPages; // two pages, allocated by the start of the effect
extern void* g_MagicPrimBuffer;
extern s32* g_MagicPageTask;

void MagicSelectPage(void) {
#ifdef RETAIL_JP
    g_MagicPrimBuffer = !g_dbIndex ? g_MagicPages : g_MagicPages + MAGIC_PAGE_STRIDE;
#else
    g_MagicPrimBuffer = g_dbIndex ? g_MagicPages + MAGIC_PAGE_STRIDE : g_MagicPages;
#endif
    if (g_BattleEffectCount < 2) {
        *g_MagicPageTask = EFFECT_DONE;
    }
}
