//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "snow.h"
#include "prims.h"
#include <libgte.h>
#include <libgpu.h>

// The older types of the graphics chip have the bits for the way of mixing elsewhere in the texture page.
#define SNOW_OLD_GRAPHICS() (GetGraphType() == 1 || GetGraphType() == 2)

#ifdef SNOW_SECOND_COURSE
static inline void SnowFillRect(TILE* tile, u_long* ot, s32 color, u32 xy, u32 wh) {
    SNOW_SET_TAG(tile, 3);
    *(u32*)&tile->r0 = color | SNOW_CODE_TILE_SEMI_TRANS;
    *(u32*)&tile->x0 = xy;
    *(u32*)&tile->w = wh;
    AddPrim(ot, tile);
}

// Takes the level away from every color on the screen.
void SnowDrawFadeToBlack(s32 level, u_long* ot) {
    TILE* tile;
    DR_MODE* mode;

    level = level | ((level << 16) | (level << 8));
    tile = (TILE*)g_SnowPrim;
    SnowFillRect(tile, ot, level, SNOW_SCREEN_XY, SNOW_SCREEN_WH);
    mode = (DR_MODE*)(tile + 1);
    SetDrawMode(mode, 1, 0, SNOW_OLD_GRAPHICS() ? 0x100 : 0x40, NULL);
    AddPrim(ot, mode);
    g_SnowPrim = (u8*)(mode + 1);
}
#endif

// Adds the level to every color on the screen, up to white.
void SnowDrawFadeToWhite(u32 level, u_long* ot) {
    SnowRect* tile;
    DR_MODE* drMode;
    u32 tpage;

    level |= (level << 16) | (level << 8);
    tile = (SnowRect*)g_SnowPrim;
    SNOW_SET_TAG(tile, 3);
    tile->colorCode = level | SNOW_CODE_TILE_SEMI_TRANS;
    tile->xy = SNOW_SCREEN_XY;
    tile->wh = SNOW_SCREEN_WH;
    AddPrim(ot, tile);

    drMode = (DR_MODE*)(tile + 1);
    if (SNOW_OLD_GRAPHICS()) {
        tpage = 0x80;
    } else {
        tpage = 0x20;
    }
    SetDrawMode(drMode, 1, 0, tpage, NULL);
    AddPrim(ot, drMode);
    g_SnowPrim = (u8*)(drMode + 1);
}

// Covers the screen with one color.
void SnowFillScreen(u32 rgb, u_long* ot) {
    SnowRect* tile;

    tile = (SnowRect*)g_SnowPrim;
    SNOW_SET_TAG(tile, 3);
    tile->colorCode = (rgb & 0xFFFFFF) | SNOW_CODE_TILE_RAW;
    tile->xy = SNOW_SCREEN_XY;
    tile->wh = SNOW_SCREEN_WH;
    AddPrim(ot, tile);
    g_SnowPrim = (u8*)(tile + 1);
}
