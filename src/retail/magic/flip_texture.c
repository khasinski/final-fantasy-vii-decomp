//! PSYQ=3.3 CC1=2.6.3

#include "effect.h"

// The effect slot holds the page index independently of the display buffer.
typedef struct {
    s16 startFrame;
    s16 page;
    u8 pad[28];
} MagicPageEffect;

extern MagicPageEffect g_BattleEffectSlots[];
extern u_long g_MagicTexture[];
extern u_long g_MagicPage[];

// Only one page of its own: the texture is in VRAM by now, so its memory serves as the other.
void MagicFlipPage(void) {
    MagicPageEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicPrimBuffer = effect->page == 0 ? g_MagicPage : g_MagicTexture;
    effect->page ^= 1;
    if (g_BattleEffectCount < 2) {
        effect->startFrame = EFFECT_DONE;
    }
}
