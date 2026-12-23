//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

#define BAND_LINES 170
#define BAND_WIDTH 320

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad4[14];
} MagicBandEffect;

typedef struct {
    u32 left; // with the clut
    u32 right; // with the page
} MagicBandTexture;

extern MagicBandEffect g_BattleEffectSlots[];
extern MagicBandTexture g_MagicBandTextures[];

// nanntoka 0xc74. Not matching: the colour and the constant of the division are set up in the other order.
// Covers the screen with lines of a picture, seven for every ten.
void MagicDrawBand(void) {
    MagicBandEffect* effect = CURRENT_EFFECT;
    POLY_FT4* prim = g_MagicPrimBuffer;
    u32 left;
    u32 right;
    s32 start;
    s32 end;
    s32 row;
    s32 i;

    left = g_MagicBandTextures[effect->frame].left;
    right = g_MagicBandTextures[effect->frame].right;
    start = 0;
    end = BAND_WIDTH;
    for (i = 0; i < BAND_LINES; i++) {
        row = i * 7 / 10 << 8;
        *(u32*)&prim->u0 = left + row;
        *(u32*)&prim->u1 = right + row;
        *(u32*)&prim->u2 = left + row + 0x10000;
        *(u32*)&prim->u3 = right + row + 0x10000;
        *(u32*)&prim->x0 = start;
        *(u32*)&prim->x1 = end;
        *(u32*)&prim->x2 = start + (2 << 16);
        *(u32*)&prim->x3 = end + (2 << 16);
        *(u32*)&prim->r0 = 0x606060;
        setlen(prim, 9);
        setcode(prim, 0x2E);
        start += 1 << 16;
        end += 1 << 16;
        addPrim(&g_cDb->ot[4], prim);
        prim++;
    }
    g_MagicPrimBuffer = prim;
    if (effect->frame >= 9) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
