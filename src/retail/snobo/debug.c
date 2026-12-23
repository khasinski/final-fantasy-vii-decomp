//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "snow.h"
#include "yaw.h"
#include <inline_o.h>
#include <libgpu.h>

typedef struct {
    /* 0x00 */ s32 segment;
    /* 0x04 */ u8 pad04[0x3C];
    /* 0x40 */ MATRIX mat;
} SnowDebugWork;

// The start and the end of the X, the Z and the Y axis.
SVECTOR g_SnowAxisVerts[6] = {{-32, 0, 0}, {32, 0, 0}, {0, 0, 32}, {0, 0, -64}, {0, 0, 0}, {0, -96, 0}};
CVECTOR g_SnowAxisColors[3] = {{0, 0, 240}, {240, 0, 0}, {240, 0, 0}};

// Neither is called.
void SnowDrawDebugAxes(MATRIX* mat) {
    SVECTOR v;
    s32 otz;
    LINE_F2* line;
    SVECTOR* src;
    s32 i;

    gte_SetRotMatrix(mat);
    gte_SetTransMatrix(mat);

    line = (LINE_F2*)g_SnowPrim;
    src = g_SnowAxisVerts;
    for (i = 0; i < 3; i++, line++) {
        setLineF2(line);
        line->r0 = g_SnowAxisColors[i].r;
        line->g0 = g_SnowAxisColors[i].g;
        line->b0 = g_SnowAxisColors[i].b;

        v.vx = src->vx;
        v.vy = src->vy;
        v.vz = src->vz;
        src++;
        gte_ldv0(&v);
        gte_rtps();
        gte_stsxy2(&line->x0);
        gte_stszotz(&otz);

        v.vx = src->vx;
        v.vy = src->vy;
        v.vz = src->vz;
        src++;
        gte_ldv0(&v);
        gte_rtps();
        gte_stsxy2(&line->x1);
        gte_stszotz(&otz);

        addPrim(g_SnowOt, line);
    }

    g_SnowPrim = (u8*)line;
}

void SnowDrawDebugTri(SnowDebugWork* work, SVECTOR* verts) {
    SnowCourse* course;
    u16* sc;
    s32 yaw;
    s16 sinVal;
    s16 cosVal;
    SnowPoint* point;
    MATRIX* mat;
    POLY_G3* prim;

    work->segment = g_SnowSegment;
    course = g_SnowCourse;
    yaw = course->headings[work->segment];
    sc = g_SnowSinCos[yaw & 0xFFF];
    sinVal = sc[SNOW_SIN];
    cosVal = sc[SNOW_COS];

    work->mat.m[1][1] = 0x1000;
    work->mat.m[0][1] = 0;
    work->mat.m[1][0] = 0;
    work->mat.m[1][2] = 0;
    work->mat.m[2][1] = 0;
    work->mat.m[0][2] = sinVal;
    work->mat.m[2][0] = -sinVal;
    work->mat.m[0][0] = cosVal;
    work->mat.m[2][2] = cosVal;

    point = &course->points[work->segment];
    work->mat.t[0] = point->x - g_SnowCamPos.x;
    work->mat.t[1] = point->y - g_SnowCamPos.y;
    work->mat.t[2] = point->z - g_SnowCamPos.z;

    mat = &work->mat;
    gte_SetRotMatrix(&g_SnowCamMat);
    gte_ldclmv(&mat->m[0][0]);
    gte_rtir();
    gte_stclmv(&mat->m[0][0]);
    gte_ldclmv(&work->mat.m[0][1]);
    gte_rtir();
    gte_stclmv(&work->mat.m[0][1]);
    gte_ldclmv(&work->mat.m[0][2]);
    gte_rtir();
    gte_stclmv(&work->mat.m[0][2]);
    gte_SetTransMatrix(&g_SnowCamMat);
    gte_ldlv0(&work->mat.t[0]);
    gte_rt();
    gte_stlvl(&work->mat.t[0]);

    gte_SetRotMatrix(mat);
    gte_SetTransMatrix(mat);

    prim = (POLY_G3*)g_SnowPrim;
    prim->tag = 0x06000000;
    *(u32*)&prim->r0 = 0x30F08080;
    *(u32*)&prim->r1 = 0x0080F080;
    *(u32*)&prim->r2 = 0x008080F0;

    gte_ldv3(&verts[0], &verts[1], &verts[2]);
    gte_rtpt();
    gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);

    AddPrim(&g_SnowOt[1], prim);
    g_SnowPrim = (u8*)(prim + 1);
}
