//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "snow.h"
#include "prims.h"
#include <libgte.h>
#include <libgpu.h>

#ifdef SNOW_SECOND_COURSE
static inline void SnowFillRect(TILE* tile, u_long* ot, s32 color, u32 xy, u32 wh) {
    *(u32*)tile = 0x03000000;
    *(u32*)&tile->r0 = color | 0x62000000;
    *(u32*)&tile->x0 = xy;
    *(u32*)&tile->w = wh;
    AddPrim(ot, tile);
}

void SnowDrawFadeToBlack(s32 level, u_long* ot) {
    TILE* tile;
    DR_MODE* mode;

    level = level | ((level << 16) | (level << 8));
    tile = (TILE*)g_SnowPrim;
    SnowFillRect(tile, ot, level, 0xFF88FF60, 0x00F00140);
    mode = (DR_MODE*)(tile + 1);
    SetDrawMode(mode, 1, 0, GetGraphType() == 1 || GetGraphType() == 2 ? 0x100 : 0x40, NULL);
    AddPrim(ot, mode);
    g_SnowPrim = (u8*)(mode + 1);
}
#endif

void SnowDrawFade(u32 level, u_long* ot) {
    SnowRect* tile;
    DR_MODE* drMode;
    u32 tpage;

    level |= (level << 16) | (level << 8);
    tile = (SnowRect*)g_SnowPrim;
    tile->tag = 0x03000000;
    tile->colorCode = level | 0x62000000;
    tile->xy = 0xFF88FF60;
    tile->wh = 0x00F00140;
    AddPrim(ot, tile);

    drMode = (DR_MODE*)(tile + 1);
    if (GetGraphType() == 1 || GetGraphType() == 2) {
        tpage = 0x80;
    } else {
        tpage = 0x20;
    }
    SetDrawMode(drMode, 1, 0, tpage, NULL);
    AddPrim(ot, drMode);
    g_SnowPrim = (u8*)(drMode + 1);
}

void SnowDrawColorFade(u32 rgb, u_long* ot) {
    SnowRect* tile;

    tile = (SnowRect*)g_SnowPrim;
    tile->tag = 0x03000000;
    tile->colorCode = (rgb & 0xFFFFFF) | 0x61000000;
    tile->xy = 0xFF88FF60;
    tile->wh = 0x00F00140;
    AddPrim(ot, tile);
    g_SnowPrim = (u8*)(tile + 1);
}
