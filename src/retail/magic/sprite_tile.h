#ifndef MAGIC_SPRITE_TILE_H
#define MAGIC_SPRITE_TILE_H

#include "effect.h"

typedef struct {
    s16 x;
    s16 y;
    u8 u;
    u8 pad05;
    u8 v;
    u8 pad07;
    s32 wh;
    u32 rgbCode;
    u16 tpage;
    u16 clut;
} MagicTileDesc;

void* MagicAddSpriteTile(MagicTileDesc* desc, u_long* ot, SPRT* prim);

#endif
