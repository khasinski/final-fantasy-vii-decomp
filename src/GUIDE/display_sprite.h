#ifndef GUIDE_DISPLAY_SPRITE_H
#define GUIDE_DISPLAY_SPRITE_H

#include "display.h"
#include "anim.h"

#define TEXPAGE_MASK 0x1F

typedef struct {
    u32 tag, mode, color, xy, uv, size;
} SpriteBox;

#define SPRITE_MODE(sprite, attr) \
    (0xE1000200 | ((sprite)->tpage & TEXPAGE_MASK) | (((attr) >> 17) & 0x180) | (((attr) >> 23) & 0x60))
#define SPRITE_UV(sprite, u, v) \
    ((u) | (v) << 8 | (u32)(sprite)->clutY << 22 | ((u32)(sprite)->clutX << 12 & 0x3F0000))

#endif
