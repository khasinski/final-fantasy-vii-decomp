//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"
#include "effect_prims.h"

// Draws one frame of a sprite animation with the matrix that is set. It sorts into the buckets
// of the current frame and does not look at ot.
void* MagicAddProjectedSprite(SpriteRenderDesc* desc, u_long* ot, s32 shift, POLY_FT4* prim) {
    Vahamut0SpritePtr pos;
    s32 count;
    s32 otz;
    u16 width;
    u16 height;
    u16 uSize;
    u16 vSize;
    s32 i;

    pos.frame = (Vahamut0SpriteFrame*)desc->frames->frames;
    for (i = 0; i < desc->frameIndex; i++) {
        pos.quad = &pos.frame->quads[pos.frame->quadCount];
    }
    count = pos.frame->quadCount;
    pos.quad = pos.frame->quads;
    g_MagicSpriteWork->corners[0].vz = g_MagicSpriteWork->corners[1].vz = g_MagicSpriteWork->corners[2].vz =
        g_MagicSpriteWork->corners[3].vz = 0;
    for (i = 0; i < count; i++, pos.quad++) {
        s32 u;
        s32 v;

        width = pos.quad->width;
        uSize = width >> 8;
        width &= 0xFF;
        height = pos.quad->height;
        vSize = height >> 8;
        height &= 0xFF;
        g_MagicSpriteWork->corners[0].vx = g_MagicSpriteWork->corners[2].vx = pos.quad->x << 5;
        g_MagicSpriteWork->corners[1].vx = g_MagicSpriteWork->corners[3].vx = (width + pos.quad->x) << 5;
        g_MagicSpriteWork->corners[0].vy = g_MagicSpriteWork->corners[1].vy = pos.quad->y << 5;
        g_MagicSpriteWork->corners[2].vy = g_MagicSpriteWork->corners[3].vy = (height + pos.quad->y) << 5;
        otz = RotAverage4(&g_MagicSpriteWork->corners[0], &g_MagicSpriteWork->corners[1],
                          &g_MagicSpriteWork->corners[2], &g_MagicSpriteWork->corners[3], (long*)&prim->x0,
                          (long*)&prim->x1, (long*)&prim->x2, (long*)&prim->x3, &g_MagicSpriteWork->depthCue,
                          &g_MagicSpriteWork->flag);
        if (!(g_MagicSpriteWork->flag & GTE_CLIP_FLAGS)) {
            *(u32*)prim = PRIM_LENGTH(9);
            PRIM_WORD(prim->r0) = *(u32*)&desc->color;
            prim->clut = pos.quad->clut;
            prim->tpage = pos.quad->tpage;
            u = (u8)pos.quad->u;
            prim->u0 = prim->u2 = u;
            prim->u1 = prim->u3 = uSize + u;
            v = (u8)pos.quad->v;
            prim->v0 = prim->v1 = v;
            prim->v2 = prim->v3 = vSize + v;
            addPrim(&g_cDb->ot[otz >> (14 - shift)], prim);
            prim++;
        }
    }
    return prim;
}
