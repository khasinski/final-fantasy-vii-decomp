//! PSYQ=4.0 CC1=2.7.2 UNROLL=true FORCE_ADDR=true

#include <game.h>
#include <libgte.h>
#include <psxsdk/inline_c.h>
#include "chocobo_retail.h"

void ChocoboDrawBackdrop(void) {
    ChocoboBackdropTri* tri;
    POLY_G3* p;
    OT_TYPE* ot;
    s32 flag;
    VECTOR unused;
    s32 opz;
    ChocoboGpuBuffer** gfx;
    s32 i;
    s32 n;

    n = 0;
    for (i = 0; i < g_ChocoboTrack->backdropCount; i++) {
        gfx = &g_ChocoboCurBuf;
        tri = &g_ChocoboTrack->backdrop[i];
        gte_ldv3c(tri->v);
        gte_rtpt();
        p = &(*gfx)->backdropPrims[n];
        *(u32*)&p->r0 = tri->rgb[0];
        setPolyG3(p);
        gte_readflg(flag);
        if (flag < 0) {
            continue;
        }
        gte_nclip();
        *(u32*)&p->r1 = tri->rgb[1];
        *(u32*)&p->r2 = tri->rgb[2];
        gte_stopz(&opz);
        if (opz < 0) {
            continue;
        }
        if (n > 0xF8) {
            return;
        }
        gte_stsxy3_g3(p);
        ot = &(*gfx)->backdropOt[1];
        addPrim(ot, p);
        n++;
    }
}

void ChocoboDrawTrackSegments(void) {
    s32 count;
    s32 start;
    s32 end;

    count = g_ChocoboTrack->count;
    start = (g_ChocoboFirstVisibleSegment + count) % count;
    end = (g_ChocoboLastVisibleSegment + count) % count;
    g_ChocoboPrimCount = 0;
    if (end < start) {
        ChocoboDrawTrackSegmentRange(0, end);
        ChocoboDrawTrackSegmentRange(start, count);
    } else {
        ChocoboDrawTrackSegmentRange(start, end);
    }
}

// Consecutive depth FIFO stores use a single base address, as in gte_stsxy3_g3.
#define gte_stsz3c(dst) __asm__ volatile("swc2 $17,0(%0); swc2 $18,4(%0); swc2 $19,8(%0)" :: "r"(dst) : "memory")
#define gte_stsz4c(dst) \
    __asm__ volatile("swc2 $16,0(%0); swc2 $17,4(%0); swc2 $18,8(%0); swc2 $19,12(%0)" :: "r"(dst) : "memory")
#define gte_nop() __asm__ volatile("nop")

// Packed colour as the course stores it, in the fourth halfwords of the vertices.
typedef union {
    struct {
        u16 rg;
        u8 b;
        u8 pad;
    } channels;
    u32 word;
} ChocoboCourseColor;

typedef union {
    struct {
        s16 vx, vy;
    } pos;
    s32 word;
} ChocoboScreenPos;

static inline s32 Max3(s32 a, s32 b, s32 c) {
    if (a < b) {
        a = b;
    }
    if (a < c) {
        a = c;
    }
    return a;
}

static inline s32 Max4(s32 a, s32 b, s32 c, s32 d) {
    if (a < b) {
        a = b;
    }
    if (a < c) {
        a = c;
    }
    if (a < d) {
        a = d;
    }
    return a;
}

// Each of the three functions adds one primitive at the index and returns the number of used entries.
static inline s32 ChocoboDrawCourseTri(s32 id, s32 index, s32 cull) {
    s32 depth[4];
    s32 area;
    ChocoboCourseTri* tri = &g_ChocoboTrack->triangles[id];
    POLY_G3* p;
    ChocoboCourseColor color;
    s32 flag, z;

    gte_ldv3c(tri->vertex);
    gte_rtpt();
    color.channels.rg = tri->vertex[0].pad;
    color.channels.b = tri->vertex[1].pad;
    p = &g_ChocoboCurBuf->prims[index].g3;
    *(u32*)&p->r1 = color.word;
    gte_readflg(flag);
    if (flag < 0) {
        return 0;
    }
    gte_nclip();
    *(u32*)&p->r0 = tri->color;
    gte_stopz(&area);
    if (cull && area <= 0) {
        return 0;
    }
    gte_stsz3c(depth);
    setlen(p, 6);
    gte_stsxy3_g3(p);
    z = Max3(depth[0], depth[1], depth[2]);
    z /= 4;
    color.channels.rg = tri->vertex[0].pad;
    color.channels.b = tri->vertex[1].pad;
    color.channels.rg = tri->vertex[2].pad;
    color.channels.b = (u16)tri->vertex[1].pad >> 8;
    *(u32*)&p->r2 = color.word;
    addPrim(&g_ChocoboCurBuf->ot[z], p);
    return 1;
}

static inline s32 ChocoboDrawCourseQuad(s32 id, s32 index, s32 cull) {
    s32 depth[4];
    s32 area;
    ChocoboCourseQuad* quad = &g_ChocoboTrack->quads[id];
    POLY_G4* p;
    ChocoboCourseColor color;
    s32 flag, z;

    gte_ldv3c(quad->vertex);
    gte_rtpt();
    p = &g_ChocoboCurBuf->prims[index].g4;
    *(u32*)&p->r0 = quad->color0;
    setlen(p, 8);
    gte_nop();
    gte_readflg(flag);
    if (flag < 0) {
        return 0;
    }
    gte_nclip();
    *(u32*)&p->r3 = quad->color3;
    gte_stopz(&area);
    if (cull && area < 0) {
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
    z = Max4(depth[0], depth[1], depth[2], depth[3]);
    z /= 4;
    color.channels.rg = quad->vertex[3].pad;
    color.channels.b = quad->color3 >> 24;
    *(u32*)&p->r2 = color.word;
    addPrim(&g_ChocoboCurBuf->ot[z], p);
    return 1;
}

static inline s32 ChocoboDrawCourseSprite(ChocoboCourseSprite* source, s32 index) {
    ChocoboCourseSprite sprite;
    s32 z;
    ChocoboScreenPos top, bottom, right;
    s32 flag, width;
    POLY_FT4* p;

    sprite = *source;
    gte_ldv0(&sprite);
    gte_rtps();
    p = &g_ChocoboCurBuf->prims[index].ft4;
    gte_readflg(flag);
    if (flag < 0) {
        return 0;
    }
    gte_stszotz(&z);
    if (z > 4000) {
        return 0;
    }
    gte_stsxy(&top);
    if (top.pos.vx < -20 || top.pos.vy < -20 || top.pos.vx > 350 || top.pos.vy > 270) {
        return 0;
    }
    width = sprite.width * 270 / z;
    top.pos.vx -= width / 2;
    p->x0 = top.pos.vx;
    right.pos.vx = p->x0 + width;
    p->y0 = top.pos.vy;
    p->x1 = right.pos.vx;
    p->y1 = top.pos.vy;
    p->x2 = top.pos.vx;
    p->x3 = right.pos.vx;
    sprite.y -= sprite.height * 4;
    gte_ldv0(&sprite);
    gte_rtps();
    *(u16*)&p->u0 = sprite.uv0;
    *(u16*)&p->u1 = sprite.uv1;
    gte_stsxy(&bottom);
    p->y2 = p->y3 = bottom.pos.vy;
    *(u16*)&p->u2 = sprite.uv2;
    *(u16*)&p->u3 = sprite.uv3;
    *(u32*)&p->r0 = 0x2E808080;
    p->clut = sprite.clut;
    p->tpage = sprite.tpage;
    setlen(p, 9);
    addPrim(&g_ChocoboCurBuf->ot[z], p);
    return 1;
}

// The command list holds an index and a type for each primitive. The sign bit starts the next segment.
void ChocoboDrawTrackSegmentRange(s32 start, s32 end) {
    s32 count, cull;
    s32 index = g_ChocoboPrimCount;
    u32* cursor = &g_ChocoboTrack->commands[g_ChocoboTrack->commandOffsets[start]];
    u32 command;

    count = end - start;
    while ((command = *cursor) != 0xFFFFFFFF) {
        if ((s32)command < 0) {
            if (--count < 0) {
                break;
            }
            cull = g_ChocoboSegments[++start].surface & 0x80;
        }
        switch ((u8)(command >> 16)) {
        case 0:
            index += ChocoboDrawCourseTri((s16)command, index, cull);
            break;
        case 1:
            index += ChocoboDrawCourseQuad((s16)command, index, cull);
            break;
        case 33:
            index += ChocoboDrawCourseSprite(&g_ChocoboTrack->sprites[(s16)command], index);
            break;
        }
        cursor++;
        if (index >= 2495) {
            break;
        }
    }
    g_ChocoboPrimCount = index;
}
