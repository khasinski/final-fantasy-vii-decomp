#ifndef RETAIL_MAGIC_SCALED_QUAD_H
#define RETAIL_MAGIC_SCALED_QUAD_H

#include <common.h>
#include <libgpu.h>

// The data of SpriteAnim, for the drawing functions that look into it.
typedef struct {
    s16 flags;
    s16 pad;
    s16 x, y;
    u16 u, v;
    u16 tpage;
    u16 clut;
    u16 w; // of the picture; of the texture in the high byte
    u16 h;
} ScaledQuad;

typedef struct {
    s16 pad;
    s16 quadCount;
    ScaledQuad quads[1];
} ScaledFrame;

#define FRAME(head) ((ScaledFrame*)(head))

enum { QUAD_FLIP_X = 1, QUAD_FLIP_Y = 2, QUAD_TEXTURE_SIZE = 0x200 };

#endif
