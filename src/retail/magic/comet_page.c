//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

typedef struct {
    s16 startFrame;
    s16 page;
    u8 pad[28];
} MagicPageEffect;

extern MagicPageEffect g_BattleEffectSlots[];
extern u_long g_MagicTexture[];
extern u8 g_MagicPage[];
extern void* g_MagicPrimBuffer;

void BattleFixedPointRampUpdateInit(s32 level, s32 frames);

// The second page reuses the texture, which is in VRAM by then. Brightens the stage
// when the spell is over.
void MagicFlipPage(void) {
    MagicPageEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicPrimBuffer = effect->page == 0 ? g_MagicPage : (u8*)g_MagicTexture;
    effect->page ^= 1;
    if (g_BattleEffectCount < 2) {
        BattleFixedPointRampUpdateInit(0, 4);
        effect->startFrame = EFFECT_DONE;
    }
}
