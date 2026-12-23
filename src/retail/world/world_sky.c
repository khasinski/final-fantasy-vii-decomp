//! PSYQ=3.3 CC1=2.6.3
// The colours of a palette, turned around the grey axis.
#include "world_private.h"

#define PALETTE_SIZE 256
#define PALETTE_X 0
#define PALETTE_Y 480

extern SVECTOR g_WorldPaletteColors[PALETTE_SIZE];
extern s32 g_WorldPaletteNoise[PALETTE_SIZE];
extern u16 g_WorldPalette[PALETTE_SIZE];
extern s32 g_WorldPaletteScales[];
extern s32 g_WorldPaletteOffsets[];

#define SNOW_FADE_TIME 100

extern s32 g_WorldFadeSteps[];
extern s32 g_WorldFadeTimers[];

void WmFadeInSnow(s32 fade);

void WmFadeStartSnow(s32 fade) {
    WmFadeInSnow(fade);
    g_WorldFadeTimers[fade] = SNOW_FADE_TIME;
}

s32 WmFadeIsStopped(void) { return !g_WorldFadeSteps[0]; }

void WorldPaletteInit(void) {
    RECT rect;
    SVECTOR* color;
    SVECTOR* end;
    s32* noise;
    u16* pixel;
    s32 i;

    rect.x = PALETTE_X;
    rect.y = PALETTE_Y;
    rect.w = PALETTE_SIZE;
    rect.h = 1;
    StoreImage(&rect, (u_long*)g_WorldPalette);
    DrawSync(0);
    pixel = g_WorldPalette;
    end = &g_WorldPaletteColors[PALETTE_SIZE];
    for (color = g_WorldPaletteColors; color < end; color++) {
        color->vx = (*pixel << 10) & 0x7C00;
        color->vy = (*pixel << 5) & 0x7C00;
        color->vz = *pixel++ & 0x7C00;
    }
    for (i = 0, noise = g_WorldPaletteNoise; i < PALETTE_SIZE; i++) {
        *noise++ = WmRandom() * 4;
    }
}

void WorldPaletteUpdate(s32 row) {
    VECTOR color;
    MATRIX m;
    RECT rect;
    long flag;
    SVECTOR* source;
    SVECTOR* end;
    s32* noise;
    u16* pixel;
    s32 offset;

    rect.x = PALETTE_X;
    rect.y = PALETTE_Y + row;
    rect.w = PALETTE_SIZE;
    rect.h = 1;
    m.m[0][0] = m.m[1][1] = m.m[2][2] = g_WorldPaletteScales[row] << 5;
    m.m[0][1] = m.m[0][2] = m.m[1][0] = m.m[1][2] = m.m[2][0] = m.m[2][1] = 0;
    m.t[0] = 0;
    m.t[1] = 0;
    m.t[2] = g_WorldPaletteOffsets[row] << 5;
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    pixel = g_WorldPalette;
    noise = g_WorldPaletteNoise;
    end = &g_WorldPaletteColors[PALETTE_SIZE];
    for (source = g_WorldPaletteColors; source < end; source++) {
        RotTrans(source, &color, &flag);
        offset = *noise++;
        color.vx = offset + color.vx;
        color.vy = offset + color.vy;
        color.vz = offset + color.vz;
        *pixel++ = ((color.vx >> 10) & 0x1F) | ((color.vy >> 5) & 0x3E0) | (color.vz & 0x7C00);
    }
    LoadImage(&rect, (u_long*)g_WorldPalette);
}
