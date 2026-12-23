//! PSYQ=3.3

#include <common.h>
#include <libgte.h>
#include <libgpu.h>

typedef struct {
    /* 0x00 */ u16 firstTile;
    /* 0x02 */ u16 w;
    /* 0x04 */ u16 h;
    /* 0x06 */ u16 x;
    /* 0x08 */ u16 y;
    /* 0x0A */ u16 pad0A;
    /* 0x0C */ s16* offset;
    /* 0x10 */ DR_MODE drMode;
} CondorWindow;

typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u8 r0, g0, b0, code;
    /* 0x08 */ s16 x0, y0;
    /* 0x0C */ u8 u0, v0;
    /* 0x0E */ u16 clut;
} CondorTile;

typedef struct {
    /* 0x0000 */ u8 pad00[0x70];
    /* 0x0070 */ u_long ot[0x1000];
    /* 0x4070 */ CondorTile tiles[1691];
    /* 0xAA20 */ u8 padAA20[0x0C];
} CondorRenderBuf;

typedef struct {
    /* 0x0000 */ CondorTile tiles[1691];
    /* 0x69B0 */ u8 pad69B0[0x0C];
} CondorTileBuf;

extern CondorWindow g_CondorWindows[];
extern CondorRenderBuf* g_CondorCurBuf;
extern CondorTileBuf g_CondorTileBufs[2];
extern u16 g_CondorScrollX;
extern u16 g_CondorScrollY;

void CondorDrawWindow(u16 winIdx, u16 x, u16 y) {
    u_long* ot;
    CondorWindow* win;
    CondorTile* tile;
    s16* off;
    s32 row;
    s32 col;

    ot = g_CondorCurBuf->ot;
    win = &g_CondorWindows[winIdx];
    if (x != 0xFFFF) {
        win->x = x;
        win->y = y;
    }
    off = win->offset;
    if (off != NULL) {
        win->x += off[0];
        win->y += off[1];
    }
    tile = &g_CondorCurBuf->tiles[win->firstTile];
    for (row = 0; row < win->h * 16; row += 16) {
        for (col = 0; col < win->w * 16; col += 16, tile++) {
            tile->x0 = win->x + col - g_CondorScrollX;
            tile->y0 = win->y + row - g_CondorScrollY;
            addPrim(ot, tile);
        }
    }
    AddPrim(ot, &win->drMode);
}

void CondorSetWindowClut(u16 winIdx, u16 clutIdx) {
    CondorWindow* win;
    s32 count;
    CondorTile* p0;
    CondorTile* p1;
    u16 clut;
    s32 i;

    win = &g_CondorWindows[winIdx];
    count = win->w * win->h;
    p0 = &g_CondorTileBufs[0].tiles[win->firstTile];
    p1 = &g_CondorTileBufs[1].tiles[win->firstTile];
    clut = GetClut(0x380, clutIdx + 240);
    for (i = 0; i < count; i++) {
        p1->clut = clut;
        p0->clut = clut;
        p0++;
        p1++;
    }
}
