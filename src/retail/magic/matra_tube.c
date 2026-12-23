//! PSYQ=3.3 CC1=2.6.3
#include "matra.h"
#include "gte_far_color.h"

// Adds the four sides between the last two rings of corners.
void MagicAddTube(MagicTubeWork* work, s32 step, s32 steps, s32 reverse) {
    POLY_G4* poly;
    s32 near;
    s32 far;
    s32 otz;
    s32 i;

    if (reverse) {
        near = work->lastColor;
        far = work->color;
    } else {
        gte_SetFarColor(0x60, 0x60, 0x60);
        i = (0x1000 / steps) * step;
        gte_ldrgb(&work->base);
        gte_lddp(i);
        gte_dpcs();
        gte_strgb(&work->color);
        near = work->color;
        far = work->lastColor;
    }
    poly = g_MagicPrimBuffer;
    otz = (work->lastOtz + work->otz) >> 3;
    for (i = 0; i < 4; i++) {
        *(s32*)&poly->x0 = work->screen[i];
        *(s32*)&poly->x1 = work->screen[(i + 1) & 3];
        *(s32*)&poly->x2 = work->lastScreen[i];
        *(s32*)&poly->x3 = work->lastScreen[(i + 1) & 3];
        *(s32*)&poly->r0 = near;
        *(s32*)&poly->r1 = near;
        *(s32*)&poly->r2 = far;
        *(s32*)&poly->r3 = far;
        setlen(poly, 8);
        poly->code = 0x3A;
        addPrim(&g_cDb->ot[otz], poly);
        poly++;
    }
    g_MagicPrimBuffer = poly;
}

// Projects the corners of the tube at its end, or one more length ahead.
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
    gte_SetRotMatrix(&work->view);
    gte_SetTransMatrix(&work->view);
    gte_ldv3(&work->corners[0], &work->corners[1], &work->corners[2]);
    gte_rtpt();
    gte_stsxy3(&work->screen[0], &work->screen[1], &work->screen[2]);
    gte_ldv0(&work->corners[3]);
    gte_rtps();
    gte_stsxy(&work->screen[3]);
    gte_avsz4();
    gte_stotz(&work->otz);
}

// The missile itself, ahead of its trail.
void MagicDrawMissile(MagicTubeWork* work) {
    VECTOR scale;
    s32 length = SquareRoot0(work->length) >> 2;

    work->matrix.t[0] += (length * work->direction.vx) >> 12;
    work->matrix.t[1] += (length * work->direction.vy) >> 12;
    work->matrix.t[2] += (length * work->direction.vz) >> 12;
    scale.vx = scale.vy = scale.vz = g_MagicMissileSize;
    ScaleMatrix(&work->matrix, &scale);
    CompMatrix(&g_BattleWorldView, &work->matrix, &work->view);
    gte_SetRotMatrix(&work->view);
    gte_SetTransMatrix(&work->view);
    MATRA_MODEL->model = g_MagicMissileModel;
    MATRA_MODEL->flags = MODEL_DEPTH_CUE;
    MATRA_MODEL->uvOffset = 0;
    MATRA_MODEL->color = 0;
    MATRA_MODEL->tpage = 0;
    MATRA_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(MATRA_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
}
