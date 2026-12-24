//! PSYQ=3.3 CC1=2.6.3
// A part of bio.c, biora.c, bioga1.c and bioga2.c.
#include "bio.h"
#include "effect_prims.h"

#ifndef BUBBLE_FADE_FRAMES
#define BUBBLE_FADE_FRAMES 10
#endif
#ifndef BUBBLE_LEVEL
#define BUBBLE_LEVEL 0x80 // biora and bioga2 have -0x80, which is the same in a byte
#endif

// Rises for ten frames as it is, then fades.
void MagicDrawBubble(void) {
    MagicBioEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < 10) {
        PRIM_WORD(g_MagicBubble.color) = FT4_GREY;
    } else if ((frame -= 10) < BUBBLE_FADE_FRAMES) {
        g_MagicBubble.color.cd = PRIM_POLY_FT4 | PRIM_TRANS;
        g_MagicBubble.color.r = g_MagicBubble.color.g = g_MagicBubble.color.b =
            -(frame * 0x80) / BUBBLE_FADE_FRAMES + BUBBLE_LEVEL;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicBubble.frameIndex = effect->frame % 7;
    BattleSetBillboardMatrix(&effect->pos, effect->size, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBubble, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vy -= effect->speed;
    }
}
