//! PSYQ=3.5

#include <common.h>
#include <libgte.h>
#include <libgpu.h>
#include <inline_o.h>

typedef struct {
    /* 0x00 */ s16 sin;
    /* 0x02 */ s16 cos;
} SnoboSinCos;

typedef struct {
    /* 0x00 */ s32 vx;
    /* 0x04 */ s32 vy;
    /* 0x08 */ s32 vz;
} SnoboVec3;

typedef struct {
    /* 0x00 */ u8 pad00[0x18];
    /* 0x18 */ s16* segYaws;
    /* 0x1C */ SnoboVec3* segPositions;
} SnoboCourse;

typedef struct {
    /* 0x00 */ s32 segIdx;
    /* 0x04 */ u8 pad04[0x3C];
    /* 0x40 */ MATRIX mat;
} SnoboDebugWork;

extern s16 g_SnoboSegIdx;
extern SnoboCourse* g_SnoboCourse;
extern SnoboSinCos g_SnoboSinCosTable[];
extern VECTOR g_SnoboCamOrigin;
extern MATRIX g_SnoboCamMat;
extern u_long* g_SnoboOt;
extern POLY_G3* g_SnoboPrimPtr;

void SnoboDrawDebugTri(SnoboDebugWork* work, SVECTOR* verts) {
    SnoboCourse* course;
    SnoboSinCos* sc;
    s32 yaw;
    s16 sinVal;
    s16 cosVal;
    SnoboVec3* segPos;
    MATRIX* mat;
    POLY_G3* prim;

    work->segIdx = g_SnoboSegIdx;
    course = g_SnoboCourse;
    yaw = course->segYaws[work->segIdx];
    sc = &g_SnoboSinCosTable[yaw & 0xFFF];
    sinVal = sc->sin;
    cosVal = sc->cos;

    work->mat.m[1][1] = 0x1000;
    work->mat.m[0][1] = 0;
    work->mat.m[1][0] = 0;
    work->mat.m[1][2] = 0;
    work->mat.m[2][1] = 0;
    work->mat.m[0][2] = sinVal;
    work->mat.m[2][0] = -sinVal;
    work->mat.m[0][0] = cosVal;
    work->mat.m[2][2] = cosVal;

    segPos = &course->segPositions[work->segIdx];
    work->mat.t[0] = segPos->vx - g_SnoboCamOrigin.vx;
    work->mat.t[1] = segPos->vy - g_SnoboCamOrigin.vy;
    work->mat.t[2] = segPos->vz - g_SnoboCamOrigin.vz;

    mat = &work->mat;
    gte_SetRotMatrix(&g_SnoboCamMat);
    gte_ldclmv(&mat->m[0][0]);
    gte_rtir();
    gte_stclmv(&mat->m[0][0]);
    gte_ldclmv(&work->mat.m[0][1]);
    gte_rtir();
    gte_stclmv(&work->mat.m[0][1]);
    gte_ldclmv(&work->mat.m[0][2]);
    gte_rtir();
    gte_stclmv(&work->mat.m[0][2]);
    gte_SetTransMatrix(&g_SnoboCamMat);
    gte_ldlv0(&work->mat.t[0]);
    gte_rt();
    gte_stlvl(&work->mat.t[0]);

    gte_SetRotMatrix(mat);
    gte_SetTransMatrix(mat);

    prim = g_SnoboPrimPtr;
    prim->tag = 0x06000000;
    *(u32*)&prim->r0 = 0x30F08080;
    *(u32*)&prim->r1 = 0x0080F080;
    *(u32*)&prim->r2 = 0x008080F0;

    gte_ldv3(&verts[0], &verts[1], &verts[2]);
    gte_rtpt();
    gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);

    AddPrim(&g_SnoboOt[1], prim);
    g_SnoboPrimPtr = prim + 1;
}
