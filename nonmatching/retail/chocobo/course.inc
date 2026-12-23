#include "../../../src/retail/chocobo/chocobo_retail.h"
#include <psxsdk/inline_c.h>

// Consecutive depth FIFO stores use a single base address, as in gte_stsxy3_g3.
#define gte_stsz3c(dst) __asm__ volatile ("swc2 $17,0(%0); swc2 $18,4(%0); swc2 $19,8(%0)" : : "r"(dst) : "memory")
#define gte_stsz4c(dst) __asm__ volatile ("swc2 $16,0(%0); swc2 $17,4(%0); swc2 $18,8(%0); swc2 $19,12(%0)" : : "r"(dst) : "memory")

typedef union {
    struct {
        u16 rg;
        u8 b;
        u8 pad;
    } channels;
    u32 word;
} ChocoboCourseColor;

static inline s32 ChocoboDrawCourseTri(ChocoboCourseTri* tri, s32 index, s32 cull, s32* depth, s32* area) {
    POLY_G3* p;
    ChocoboCourseColor color;
    s32 flag, z;

    gte_ldv3c(tri->vertex);
    gte_rtpt();
    color.channels.rg = tri->vertex[0].pad;
    color.channels.b = tri->vertex[1].pad;
    p = (POLY_G3*)&g_ChocoboCurBuf->prims[index];
    *(u32*)&p->r1 = color.word;
    gte_readflg(flag);
    if (flag < 0) {
        return 0;
    }
    gte_nclip();
    *(u32*)&p->r0 = tri->color;
    gte_stopz(area);
    if (cull && *area <= 0) {
        return 0;
    }
    gte_stsz3c(depth);
    setlen(p, 6);
    gte_stsxy3_g3(p);
    z = depth[0];
    if (z < depth[1]) {
        z = depth[1];
    }
    if (z < depth[2]) {
        z = depth[2];
    }
    z /= 4;
    color.channels.rg = tri->vertex[0].pad;
    color.channels.b = tri->vertex[1].pad;
    color.channels.rg = tri->vertex[2].pad;
    color.channels.b = (u16)tri->vertex[1].pad >> 8;
    *(u32*)&p->r2 = color.word;
    addPrim(&g_ChocoboCurBuf->ot[z], p);
    return 1;
}

static inline s32 ChocoboDrawCourseQuad(ChocoboCourseQuad* quad, s32 index, s32 cull, s32* depth, s32* area) {
    POLY_G4* p;
    ChocoboCourseColor color;
    s32 flag, z;

    gte_ldv3c(quad->vertex);
    gte_rtpt();
    p = (POLY_G4*)&g_ChocoboCurBuf->prims[index];
    *(u32*)&p->r0 = quad->color0;
    setlen(p, 8);
    gte_readflg(flag);
    if (flag < 0) {
        return 0;
    }
    gte_nclip();
    *(u32*)&p->r2 = quad->color2;
    gte_stopz(area);
    if (cull && *area < 0) {
        return 0;
    }
    gte_stsxy3_g3(p);
    gte_ldv0(&quad->vertex[3]);
    gte_rtps();
    color.channels.b = (u16)quad->vertex[1].pad >> 8;
    color.channels.rg = quad->vertex[2].pad;
    *(u32*)&p->r1 = color.word;
    gte_readflg(flag);
    if (flag < 0) {
        return 0;
    }
    gte_stsxy(&p->x3);
    gte_stsz4c(depth);
    z = depth[0];
    if (z < depth[1]) {
        z = depth[1];
    }
    if (z < depth[2]) {
        z = depth[2];
    }
    if (z < depth[3]) {
        z = depth[3];
    }
    z /= 4;
    color.channels.rg = quad->vertex[3].pad;
    color.channels.b = quad->color2 >> 24;
    *(u32*)&p->r3 = color.word;
    addPrim(&g_ChocoboCurBuf->ot[z], p);
    return 1;
}

static inline s32 ChocoboDrawCourseSprite(ChocoboCourseSprite* source, s32 index) {
    ChocoboCourseSprite sprite;
    s32 z;
    DVECTOR top, bottom;
    s32 flag, width;
    POLY_FT4* p;

    sprite = *source;
    gte_ldv0(&sprite);
    gte_rtps();
    p = &g_ChocoboCurBuf->prims[index];
    gte_readflg(flag);
    if (flag < 0) {
        return 0;
    }
    gte_stszotz(&z);
    if (z > 4000) {
        return 0;
    }
    gte_stsxy(&top);
    if (top.vx < -20 || top.vy < -20 || top.vx > 350 || top.vy > 270) {
        return 0;
    }
    width = sprite.width * 270 / z;
    top.vx -= width / 2;
    p->x0 = top.vx;
    p->x1 = top.vx + width;
    p->y0 = top.vy;
    p->y1 = top.vy;
    p->x3 = p->x1;
    p->x2 = top.vx;
    sprite.y -= sprite.height * 4;
    gte_ldv0(&sprite);
    gte_rtps();
    *(u16*)&p->u0 = sprite.uv0;
    *(u16*)&p->u1 = sprite.uv1;
    gte_stsxy(&bottom);
    p->y2 = p->y3 = bottom.vy;
    *(u16*)&p->u2 = sprite.uv2;
    *(u16*)&p->u3 = sprite.uv3;
    *(u32*)&p->r0 = 0x2E808080;
    p->clut = sprite.clut;
    p->tpage = sprite.tpage;
    setlen(p, 9);
    addPrim(&g_ChocoboCurBuf->ot[z], p);
    return 1;
}

void ChocoboDrawTrackSegmentRange(s32 start, s32 end) {
    s32 depth[4];
    s32 area;
    s32 count, cull;
    s32 index = g_ChocoboPrimCount;
    u32* cursor = &g_ChocoboTrackHolder.track->commands[g_ChocoboTrackHolder.track->commandOffsets[start]];
    u32 command;

    count = end - start;
    while ((command = *cursor++) != 0xFFFFFFFF) {
        if ((s32)command < 0) {
            if (--count < 0) {
                break;
            }
            cull = g_ChocoboSegments[++start].drawFlags & 0x80;
        }
        switch ((u8)(command >> 16)) {
        case 0:
            index += ChocoboDrawCourseTri(&g_ChocoboTrackHolder.track->triangles[(s16)command], index, cull, depth, &area);
            break;
        case 1:
            index += ChocoboDrawCourseQuad(&g_ChocoboTrackHolder.track->quads[(s16)command], index, cull, depth, &area);
            break;
        case 33:
            index += ChocoboDrawCourseSprite(&g_ChocoboTrackHolder.track->sprites[(s16)command], index);
            break;
        }
        if (index >= 2495) {
            break;
        }
    }
    g_ChocoboPrimCount = index;
}
