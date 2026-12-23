//! PSYQ=3.3

#include <common.h>
#include <libgpu.h>
#include <libgte.h>

typedef struct {
    /* 0x00 */ DR_MODE drMode;
    /* 0x0C */ POLY_F4 poly[2];
    /* 0x3C */ SVECTOR verts[4];
} CondorShadow;

typedef struct {
    /* 0x0000 */ u8 pad0000[0x6788];
    /* 0x6788 */ CondorShadow shadow;
} CondorFrameBuf;

extern s16 g_CondorBoxX;
extern s16 g_CondorBoxY;
extern s16 g_CondorBoxW;
extern s16 g_CondorBoxH;
extern s32 g_CondorCurZ;
extern CondorFrameBuf* g_CondorCurBufPtr;

void CondorDrawShadowBox(u_long* ot, s32 bufIdx) {
    SVECTOR rot;
    SVECTOR pos;
    VECTOR scale;
    MATRIX mat;
    s32 flag;
    s32 p;
    s32 otz;
    CondorFrameBuf* buf;
    CondorShadow* sh;
    POLY_F4* poly;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    pos.vx = g_CondorBoxX - 256;
    pos.vy = g_CondorBoxY - 512;
    pos.vz = 0;
    scale.vx = g_CondorCurZ;
    scale.vy = g_CondorCurZ;
    scale.vz = g_CondorCurZ;

    PushMatrix();
    buf = g_CondorCurBufPtr;

    buf->shadow.verts[0].vx = buf->shadow.verts[2].vx = -32;
    buf->shadow.verts[1].vx = buf->shadow.verts[3].vx = g_CondorBoxW * 2;
    buf->shadow.verts[0].vy = buf->shadow.verts[1].vy = -8;
    buf->shadow.verts[2].vy = buf->shadow.verts[3].vy = g_CondorBoxH * 2;
    buf->shadow.verts[0].vz = buf->shadow.verts[1].vz = buf->shadow.verts[2].vz = buf->shadow.verts[3].vz = g_CondorCurZ * 2;

    RotMatrix(&rot, &mat);
    ScaleMatrix(&mat, &scale);
    RotTrans(&pos, (VECTOR*)mat.t, &flag);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);

    sh = &buf->shadow;
    poly = &sh->poly[bufIdx];
    RotAverageNclip4(
        &buf->shadow.verts[0],
        &buf->shadow.verts[1],
        &buf->shadow.verts[2],
        &buf->shadow.verts[3],
        (long*)&poly->x0,
        (long*)&poly->x1,
        (long*)&poly->x2,
        (long*)&poly->x3,
        &p,
        &otz,
        &flag
    );

    AddPrim(&ot[otz], poly);
    AddPrim(&ot[otz], &sh->drMode);
    PopMatrix();
}
