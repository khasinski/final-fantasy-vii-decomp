//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x40];
    /* 0x40 */ s16 minX;
    /* 0x42 */ s16 maxX;
    /* 0x44 */ s16 minY;
    /* 0x46 */ s16 maxY;
    /* 0x48 */ s16 centerX;
    /* 0x4A */ s16 centerY;
} CondorNavTri;

typedef struct {
    /* 0x00 */ u8 pad00[0x50];
    /* 0x50 */ s16 curX;
    /* 0x52 */ s16 curY;
    /* 0x54 */ u8 pad54[0x0C];
    /* 0x60 */ s16 targetX;
    /* 0x62 */ u16 pad62;
    /* 0x64 */ s16 targetY;
} CondorUnit;

extern CondorNavTri g_CondorNavTris[];
extern s32 g_CondorNavTriCount;

s16 CondorPointInTri(CondorNavTri* tri, s16 x, s16 y);

s16 CondorFindNavTri(CondorUnit* unit) {
    CondorNavTri* tri;
    s16 i;
    s16 x;
    s16 y;
    s16 ox;
    s16 oy;

    tri = g_CondorNavTris;
    x = unit->curX;
    y = unit->curY;
    ox = x + 0x4000;
    oy = y + 0x4000;

    for (i = 0; i < g_CondorNavTriCount; i++, tri++) {
        if (ox < tri->minX || ox > tri->maxX) {
            continue;
        }
        if (oy < tri->minY || oy > tri->maxY) {
            continue;
        }
        if (CondorPointInTri(tri, x, y) == 0) {
            unit->targetX = tri->centerX;
            unit->targetY = tri->centerY;
            return i;
        }
    }

    return -1;
}
