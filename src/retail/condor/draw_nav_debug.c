//! PSYQ=3.3

#include <common.h>
#include <libgte.h>
#include <libgpu.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x08];
    /* 0x08 */ SVECTOR v0;
    /* 0x10 */ SVECTOR v1;
    /* 0x18 */ SVECTOR v2;
    /* 0x20 */ s16 adj0;
    /* 0x22 */ s16 adj1;
    /* 0x24 */ s16 adj2;
    /* 0x26 */ u8 pad26[0x26];
} CondorNavTri;

typedef struct {
    /* 0x0000 */ u8 pad0000[0x67E4];
    /* 0x67E4 */ POLY_F3 selPoly[4];
} CondorBufPolys;

extern CondorNavTri g_CondorNavTris[];
extern LINE_F4 g_CondorNavLines[2][512];
extern s32 g_CondorNavTriCount;
extern s32 g_CondorDebugTriIdx;
extern CondorBufPolys* g_CondorCurBufPtr;

void CondorDrawNavDebug(u_long* ot, s32 bufIdx) {
    LINE_F4* line;
    CondorNavTri* tri;
    s32 i;
    long p;
    long otz;
    long flg;
    CondorBufPolys* buf;
    POLY_F3* poly;

    line = g_CondorNavLines[bufIdx];
    tri = g_CondorNavTris;
    for (i = 0; i < g_CondorNavTriCount; i++, tri++, line++) {
        if (RotAverageNclip4(&tri->v0, &tri->v1, &tri->v2, &tri->v0,
                             (long*)&line->x0, (long*)&line->x1, (long*)&line->x2, (long*)&line->x3,
                             &p, &otz, &flg) > 0) {
            if (otz > 0 && otz < 4096) {
                AddPrim(ot, line);
            }
        }
    }

    if (g_CondorDebugTriIdx != -1) {
        tri = &g_CondorNavTris[g_CondorDebugTriIdx];
        buf = g_CondorCurBufPtr;
        poly = &buf->selPoly[0];
        RotAverageNclip3(&tri->v0, &tri->v1, &tri->v2,
                         (long*)&poly->x0, (long*)&poly->x1, (long*)&poly->x2,
                         &p, &otz, &flg);
        AddPrim(ot, poly);

        poly = &buf->selPoly[1];
        if (g_CondorNavTris[g_CondorDebugTriIdx].adj0 != -1) {
            tri = &g_CondorNavTris[g_CondorNavTris[g_CondorDebugTriIdx].adj0];
            RotAverageNclip3(&tri->v0, &tri->v1, &tri->v2,
                             (long*)&poly->x0, (long*)&poly->x1, (long*)&poly->x2,
                             &p, &otz, &flg);
            AddPrim(ot, poly);
        }

        poly = &buf->selPoly[2];
        if (g_CondorNavTris[g_CondorDebugTriIdx].adj1 != -1) {
            tri = &g_CondorNavTris[g_CondorNavTris[g_CondorDebugTriIdx].adj1];
            RotAverageNclip3(&tri->v0, &tri->v1, &tri->v2,
                             (long*)&poly->x0, (long*)&poly->x1, (long*)&poly->x2,
                             &p, &otz, &flg);
            AddPrim(ot, poly);
        }

        poly = &buf->selPoly[3];
        if (g_CondorNavTris[g_CondorDebugTriIdx].adj2 != -1) {
            tri = &g_CondorNavTris[g_CondorNavTris[g_CondorDebugTriIdx].adj2];
            RotAverageNclip3(&tri->v0, &tri->v1, &tri->v2,
                             (long*)&poly->x0, (long*)&poly->x1, (long*)&poly->x2,
                             &p, &otz, &flg);
            AddPrim(ot, poly);
        }
    }
}
