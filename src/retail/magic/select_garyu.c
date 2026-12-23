//! PSYQ=3.3 CC1=2.6.3

#include "garyu.h"

#define MAGIC_PAGE_STRIDE 0xE000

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
