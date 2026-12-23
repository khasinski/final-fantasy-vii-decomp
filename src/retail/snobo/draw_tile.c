//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "draw.h"
#include <inline_o.h>

#ifndef gte_ldsxy3
#define gte_ldsxy3(r0, r1, r2)                                                                                         \
    {                                                                                                                  \
        __asm__ volatile("move  $12,%0" : : "r"(r0) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("move  $13,%0" : : "r"(r1) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("move  $14,%0" : : "r"(r2) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("mtc2  $12,$12" : : : "$12", "$13", "$14", "$15", "memory");                                  \
        __asm__ volatile("mtc2  $14,$14" : : : "$12", "$13", "$14", "$15", "memory");                                  \
        __asm__ volatile("mtc2  $13,$13" : : : "$12", "$13", "$14", "$15", "memory");                                  \
    }
#endif

typedef struct {
    u32 tag;
    u32 color;
    u32 xy[3];
} SnowFlatPrim;

typedef struct {
    u32 tag;
    struct {
        u32 color, xy;
    } v[3];
} SnowTriPrim;

typedef struct {
    u32 tag;
    struct {
        u32 color, xy;
    } v[4];
} SnowQuadPrim;

extern u32 g_SnowMapColors[][2];

#define SNOW_NEAR 0x1000
#ifdef SNOW_SECOND_COURSE
#define SNOW_IS_FLAT(work) ((work)->flat)
#else
#define SNOW_IS_FLAT(work) ((work)->flat & 1)
#endif

void SnowDrawTile(SnowDrawWork* work) {
    s32 i;
    s32 column;
    u32 poly;
    u32* polys;

    if (!SNOW_IS_FLAT(work)) {
        if (work->sz[45] < SNOW_NEAR) {
            SnowTriPrim* prim = (SnowTriPrim*)work->prim;

            s32 a, b, c;
            u32 depth;

            polys = (u32*)work->tile->polys;
            for (i = SNOW_TILE_POLYS - 1; i != -1; i--) {
                a = *polys++;
                b = (u32)a >> 8;
                c = (u32)a >> 16;
                a &= 0xFF;
                b &= 0xFF;
                c &= 0xFF;
                gte_ldsxy3(work->sxy[a], work->sxy[b], work->sxy[c]);
                gte_nclip();
                gte_stopz(&work->facing);
                if (work->facing >= 0) {
                    depth = work->sz[a];
                    if (depth < work->sz[b]) {
                        depth = work->sz[b];
                    }
                    if (depth < work->sz[c]) {
                        depth = work->sz[c];
                    }
                    depth = (s32)depth >> 2;
                    if (depth - 1 < 0xFFF) {
                        prim->tag = 0x06000000;
                        prim->v[0].color = work->colors[a];
                        prim->v[0].xy = work->sxy[a];
                        prim->v[1].color = work->colors[b];
                        prim->v[1].xy = work->sxy[b];
                        prim->v[2].color = work->colors[c];
                        prim->v[2].xy = work->sxy[c];
                        addPrim(&work->ot[depth], prim);
                        prim++;
                    }
                }
            }
            work->prim = (u_long*)prim;
        } else {
            SnowQuadPrim* prim = (SnowQuadPrim*)work->prim;
            s32 a, b, c, d;
            u32 depth;

            a = 0;
            column = 0;
            do {
                b = a + 1;
                c = a + SNOW_ROW;
                d = a + SNOW_ROW + 1;
                gte_ldsxy3(work->sxy[a], work->sxy[b], work->sxy[c]);
                gte_nclip();
                gte_stopz(&work->facing);
                if (work->facing >= 0) {
                    depth = work->sz[a];
                    if (depth < work->sz[b]) {
                        depth = work->sz[b];
                    }
                    if (depth < work->sz[c]) {
                        depth = work->sz[c];
                    }
                    if (depth < work->sz[d]) {
                        depth = work->sz[d];
                    }
                    depth = (s32)depth >> 2;
                    if (depth - 1 < 0xFFF) {
                        prim->tag = 0x08000000;
                        prim->v[0].color = work->colors[a] | 0x08000000;
                        prim->v[0].xy = work->sxy[a];
                        prim->v[1].color = work->colors[b];
                        prim->v[1].xy = work->sxy[b];
                        prim->v[2].color = work->colors[c];
                        prim->v[2].xy = work->sxy[c];
                        prim->v[3].color = work->colors[d];
                        prim->v[3].xy = work->sxy[d];
                        addPrim(&work->ot[depth], prim);
                        prim++;
                    }
                }
                column++;
                a++;
                if (column >= SNOW_ROW - 1) {
                    column = 0;
                    a++;
                }
            } while (a < SNOW_TILE_VERTS - SNOW_ROW - 1);
            work->prim = (u_long*)prim;
        }
    } else {
        SnowFlatPrim* prim = (SnowFlatPrim*)work->prim;
        s32 a, b, c, d;
        u32 depth;

        work->column = 0;
        work->flatColors[0] = g_SnowMapColors[work->courseId][0];
        work->flatColors[1] = g_SnowMapColors[work->courseId][1];
        for (a = 0; a < SNOW_TILE_VERTS - SNOW_ROW; a++) {
            if (++work->column >= SNOW_ROW) {
                work->column = 0;
                continue;
            }
            b = a + 1;
            c = a + SNOW_ROW;
            d = a + SNOW_ROW + 1;
            depth = work->sz[a];
            if (depth < work->sz[b]) {
                depth = work->sz[b];
            }
            if (depth < work->sz[c]) {
                depth = work->sz[c];
            }
            if (depth < work->sz[d]) {
                depth = work->sz[d];
            }
            depth = (s32)depth >> 2;
            if (depth - 1 < 0xFFF) {
                gte_ldsxy3(work->sxy[a], work->sxy[b], work->sxy[c]);
                gte_nclip();
                gte_stopz(&work->facing);
                if (work->facing > 0) {
                    prim->tag = 0x04000000;
                    prim->color = work->flatColors[a & 1];
                    prim->xy[0] = work->sxy[a];
                    prim->xy[1] = work->sxy[b];
                    prim->xy[2] = work->sxy[c];
                    addPrim(&work->ot[depth], prim);
                    prim++;
                }
                gte_ldsxy3(work->sxy[b], work->sxy[d], work->sxy[c]);
                gte_nclip();
                gte_stopz(&work->facing);
                if (work->facing > 0) {
                    prim->tag = 0x04000000;
                    prim->color = work->flatColors[a & 1];
                    prim->xy[0] = work->sxy[b];
                    prim->xy[1] = work->sxy[d];
                    prim->xy[2] = work->sxy[c];
                    addPrim(&work->ot[depth], prim);
                    prim++;
                }
            }
        }
        work->prim = (u_long*)prim;
    }
}
