#include <common.h>
#include <libgte.h>
#include <libgpu.h>
#include <battle/battle.h>

// BattleSpriteAnimAdd with another number of world units per pixel (1 << SPRITE_SHIFT).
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

void* SPRITE_FUNCTION(SpriteRenderDesc* desc, u_long** ot, s32 otLen, void* prim) {
    SVECTOR* corners = (SVECTOR*)0x1F800300;
    POLY_FT4* poly = prim;
    ScaledQuad* quad = (ScaledQuad*)desc->frames->frames; // first the heads of the frames before
    s32 p;
    s32 flag; // or the flags of the quad
    s32 count;
    s32 w, h;
    u8 uw, vh;
    s32 otz;
    s32 i;

    for (i = 0; i < desc->frameIndex; i++) {
        quad = &FRAME(quad)->quads[FRAME(quad)->quadCount];
    }
    count = FRAME(quad)->quadCount;
    quad = FRAME(quad)->quads;
    for (i = 0; i < count; quad++, i++) {
        uw = w = quad->w & 0xFF;
        vh = h = quad->h & 0xFF;
        corners[0].vx = corners[2].vx = quad->x << SPRITE_SHIFT;
        corners[1].vx = corners[3].vx = (w + quad->x) << SPRITE_SHIFT;
        corners[0].vy = corners[1].vy = quad->y << SPRITE_SHIFT;
        corners[2].vy = corners[3].vy = (h + quad->y) << SPRITE_SHIFT;
        corners[0].vz = corners[1].vz = corners[2].vz = corners[3].vz = 0;
        otz = RotAverage4(&corners[0], &corners[1], &corners[2], &corners[3], (s32*)&poly->x0, (s32*)&poly->x1,
                          (s32*)&poly->x2, (s32*)&poly->x3, &p, &flag);
        if (!(flag & 0x60000)) {
            *(s32*)poly = 0x9000000;
            *(s32*)&poly->r0 = *(s32*)&desc->color;
            poly->clut = quad->clut;
            poly->tpage = quad->tpage;
            flag = quad->flags;
            if (flag & QUAD_TEXTURE_SIZE) {
                uw = quad->w >> 8;
                vh = quad->h >> 8;
            }
            if (flag & QUAD_FLIP_X) {
                poly->u0 = poly->u2 = uw + quad->u - 1;
                poly->u1 = poly->u3 = quad->u;
            } else {
                poly->u0 = poly->u2 = quad->u;
                poly->u1 = poly->u3 = quad->u + uw;
            }
            if (flag & QUAD_FLIP_Y) {
                poly->v0 = poly->v1 = vh + quad->v - 1;
                poly->v2 = poly->v3 = quad->v;
            } else {
                poly->v0 = poly->v1 = quad->v;
                poly->v2 = poly->v3 = quad->v + vh;
            }
            addPrim(&g_cDb->ot[otz >> (14 - otLen)], poly);
            poly++;
        }
    }
    return poly;
}
