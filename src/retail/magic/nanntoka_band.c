//! PSYQ=3.3 CC1=2.6.3
#include "nanntoka.h"

#define BAND_LINES 170
#define BAND_WIDTH 320

typedef struct {
    u32 left; // with the clut
    u32 right; // with the page
} MagicBandTexture;

extern MagicBandTexture g_MagicBandTextures[];

// Covers the screen with lines of a picture, seven for every ten.
void MagicDrawBand(void) {
    MagicSceneEffect* effect = &CURRENT_EFFECT->scene;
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
        *(u32*)&prim->x0 = start;
        *(u32*)&prim->x1 = end;
        *(u32*)&prim->x2 = start + (2 << 16);
        *(u32*)&prim->x3 = end + (2 << 16);
        *(u32*)&prim->u0 = left + row;
        *(u32*)&prim->u1 = right + row;
        *(u32*)&prim->u2 = left + row + 0x10000;
        *(u32*)&prim->u3 = right + row + 0x10000;
        *(u32*)&prim->r0 = 0x606060;
        setlen(prim, 9);
        setcode(prim, 0x2E); // POLY_FT4, semi-transparent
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
