//! PSYQ=3.3 CC1=2.6.3
#include "reazer.h"
#include "effect_prims.h"

// Adds the four sides between the last two rings of corners.
void MagicAddTube(MagicTubeWork* work, s32 step, s32 steps, s32 reverse) {
    POLY_G4* poly;
    u32 near;
    u32 far;
    s32 otz;
    s32 i;

    if (reverse) {
        near = work->lastColor;
        far = work->color;
    } else {
        SetFarColor(0x68, 0x28, 0x28);
        DpqColor((CVECTOR*)&work->base, (0x1000 / steps) * step, (CVECTOR*)&work->color);
        near = work->color;
        far = work->lastColor;
    }
    otz = (work->lastOtz + work->otz) >> 3;
    poly = g_MagicPrimBuffer;
    for (i = 0; i < 4; i++) {
        *(s32*)&poly->x0 = work->screen[i];
        *(s32*)&poly->x1 = work->screen[(i + 1) & 3];
        *(s32*)&poly->x2 = work->lastScreen[i];
        *(s32*)&poly->x3 = work->lastScreen[(i + 1) & 3];
        *(u32*)&poly->r0 = near;
        *(u32*)&poly->r1 = near;
        *(u32*)&poly->r2 = far;
        *(u32*)&poly->r3 = far;
        setlen(poly, 8);
        poly->code = PRIM_POLY_G4 | PRIM_TRANS;
        addPrim(&g_cDb->ot[otz], poly);
        poly++;
    }
    g_MagicPrimBuffer = poly;
}

// Projects the corners of the tube at its end, or a quarter of its length further on.
void MagicProjectTube(MagicTubeWork* work, s32 radius, s32 advance) {
    if (advance) {
        advance = SquareRoot0(work->length) >> 2;
        work->matrix.t[0] += (advance * work->direction.vx) >> 12;
        work->matrix.t[1] += (advance * work->direction.vy) >> 12;
        work->matrix.t[2] += (advance * work->direction.vz) >> 12;
    } else {
        work->direction.vx = work->to.vx - work->from.vx;
        work->direction.vy = work->to.vy - work->from.vy;
        work->direction.vz = work->to.vz - work->from.vz;
        work->length = VectorNormal(&work->direction, &work->direction);
        MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicForward, &work->direction, &work->axis), &work->matrix,
                             &work->axis);
        work->matrix.t[0] = work->to.vx;
        work->matrix.t[1] = work->to.vy;
        work->matrix.t[2] = work->to.vz;
    }
    work->corners[0].vx = 0;
    work->corners[0].vy = -radius;
    work->corners[0].vz = 0;
    work->corners[1].vx = radius;
    work->corners[1].vy = 0;
    work->corners[1].vz = 0;
    work->corners[2].vx = 0;
    work->corners[2].vy = radius;
    work->corners[2].vz = 0;
    work->corners[3].vx = -radius;
    work->corners[3].vy = 0;
    work->corners[3].vz = 0;
    CompMatrix(&g_BattleWorldView, &work->matrix, &work->view);
    SetRotMatrix(&work->view);
    SetTransMatrix(&work->view);
    gte_ldv3(&work->corners[0], &work->corners[1], &work->corners[2]);
    gte_rtpt();
    gte_stsxy3(&work->screen[0], &work->screen[1], &work->screen[2]);
    gte_ldv0(&work->corners[3]);
    gte_rtps();
    gte_stsxy(&work->screen[3]);
    gte_avsz4();
    gte_stotz(&work->otz);
}

// Draws a square across the start of the tube. Nothing calls it.
void MagicDrawTubeEnd(MagicTubeWork* work, s16 radius) {
    POLY_G4* poly;

    work->direction.vx = work->to.vx - work->from.vx;
    work->direction.vy = work->to.vy - work->from.vy;
    work->direction.vz = work->to.vz - work->from.vz;
    VectorNormal(&work->direction, &work->direction);
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicForward, &work->direction, &work->axis), &work->matrix,
                         &work->axis);
    work->corners[0].vx = 0;
    work->corners[0].vy = -radius;
    work->corners[0].vz = 0;
    work->corners[1].vx = radius;
    work->corners[1].vy = 0;
    work->corners[1].vz = 0;
    work->corners[2].vx = -radius;
    work->corners[2].vy = 0;
    work->corners[2].vz = 0;
    work->corners[3].vx = 0;
    work->corners[3].vy = radius;
    work->corners[3].vz = 0;
    ApplyMatrixSV(&work->matrix, &work->corners[0], &work->corners[0]);
    ApplyMatrixSV(&work->matrix, &work->corners[1], &work->corners[1]);
    ApplyMatrixSV(&work->matrix, &work->corners[2], &work->corners[2]);
    ApplyMatrixSV(&work->matrix, &work->corners[3], &work->corners[3]);
    work->corners[0].vx += work->from.vx;
    work->corners[0].vy += work->from.vy;
    work->corners[0].vz += work->from.vz;
    work->corners[1].vx += work->from.vx;
    work->corners[1].vy += work->from.vy;
    work->corners[1].vz += work->from.vz;
    work->corners[2].vx += work->from.vx;
    work->corners[2].vy += work->from.vy;
    work->corners[2].vz += work->from.vz;
    work->corners[3].vx += work->from.vx;
    work->corners[3].vy += work->from.vy;
    work->corners[3].vz += work->from.vz;
    SetRotMatrix(&g_BattleWorldView);
    SetTransMatrix(&g_BattleWorldView);
    poly = g_MagicPrimBuffer;
    work->otz = RotAverage4(&work->corners[0], &work->corners[1], &work->corners[2], &work->corners[3],
                            (s32*)&poly->x0, (s32*)&poly->x1, (s32*)&poly->x2, (s32*)&poly->x3, &work->p, &work->flag);
    *(s32*)&poly->r0 = 0x686868;
    *(s32*)&poly->r1 = 0x686868;
    *(s32*)&poly->r2 = 0x686868;
    *(s32*)&poly->r3 = 0x686868;
    setlen(poly, 8);
    poly->code = PRIM_POLY_G4 | PRIM_TRANS;
    addPrim(&g_cDb->ot[work->otz >> 2], poly);
    poly++;
    g_MagicPrimBuffer = poly;
}
