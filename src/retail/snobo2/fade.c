//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include <common.h>
#include <libgte.h>
#include <libgpu.h>

extern u8* g_SnoboPrimPtr;

static inline void SnowFillRect(TILE* tile, u_long* ot, s32 color, u32 xy, u32 wh) {
    *(u32*)tile = 0x03000000;
    *(u32*)&tile->r0 = color | 0x62000000;
    *(u32*)&tile->x0 = xy;
    *(u32*)&tile->w = wh;
    AddPrim(ot, tile);
}

void Snow2DrawFade(s32 level, u_long* ot) {
    TILE* tile;
    DR_MODE* mode;

    level = level | ((level << 16) | (level << 8));
    tile = (TILE*)g_SnoboPrimPtr;
    SnowFillRect(tile, ot, level, 0xFF88FF60, 0x00F00140);
    mode = (DR_MODE*)(tile + 1);
    SetDrawMode(mode, 1, 0, GetGraphType() == 1 || GetGraphType() == 2 ? 0x100 : 0x40, NULL);
    AddPrim(ot, mode);
    g_SnoboPrimPtr = (u8*)(mode + 1);
}
