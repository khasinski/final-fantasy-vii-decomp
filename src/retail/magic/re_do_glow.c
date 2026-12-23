//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

#define GLOW_FRAMES 40

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    u8 pad[20];
} MagicGlowEffect;

extern MagicGlowEffect g_BattleEffectSlots[];
extern void* g_MagicPrimBuffer;
extern SpriteRenderDesc g_MagicGlow;

// A flickering ball of light that swells and shrinks over half a sine.
void MagicDrawGlow(void) {
    MagicGlowEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s16 scale = rsin(effect->frame * 51) >> 5;

    scale = scale * 128 + 4096;
    BattleSetBillboardMatrix(&effect->pos, scale, -500);
    g_MagicGlow.frameIndex = effect->frame % 2;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == GLOW_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
