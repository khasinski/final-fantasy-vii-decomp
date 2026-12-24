//! PSYQ=3.3 CC1=2.6.3

#include "flip.h"

extern u_long g_MagicPage[];

// Only one page of its own: the texture is in VRAM by now, so its memory serves as the other.
void MagicFlipPage(void) {
    MagicPageEffect* effect = CURRENT_EFFECT;

    g_MagicPrimBuffer = effect->page == 0 ? g_MagicPage : g_MagicTexture;
    effect->page ^= 1;
    if (g_BattleEffectCount < 2) {
#ifdef MAGIC_PAGE_FADE
        BattleFixedPointRampUpdateInit(0, MAGIC_PAGE_FADE);
#endif
        effect->startFrame = EFFECT_DONE;
    }
}
