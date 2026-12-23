//! PSYQ=3.3 CC1=2.6.3
#include "lv4jibak.h"
#include <psxsdk/inline_c.h>

void MagicDrawArcSegment(ArcWork* work, ArcNode* node, s32 color);
void MagicProjectArcNode(ArcWork* work, ArcNode* node, s16 width);

void MagicDrawArc(ArcWork* work, MagicArc* arc, s32 color) {
    ArcNode* node;
    s32 i;
    s32 j;

    MagicProjectArcNode(work, &arc->nodes[arc->first], ARC_WIDTH);
    for (i = arc->first; i < arc->count; i++) {
        for (j = 0; j < 4; j++) {
            work->lastCorners[j] = work->corners[j];
        }
        node = &arc->nodes[i + 1];
        work->lastOtz = work->otz;
        MagicProjectArcNode(work, node, ARC_WIDTH);
        MagicDrawArcSegment(work, node, color);
    }
}

void MagicDrawArcSegment(ArcWork* work, ArcNode* node, s32 color) {
    DR_MODE* mode;
    POLY_F4* prim;
    s32 otz;
    s32 next;
    s32 i;

    otz = (work->lastOtz + work->otz) >> 3;
    if (otz < 0) {
        return;
    }
    mode = g_MagicPrimBuffer;
    SetDrawMode(mode, 0, 1, 0x20, NULL);
    addPrim(&g_cDb->ot[otz], mode);
    mode++;
    prim = (POLY_F4*)mode;
    for (i = 0; i < 4; i = next, prim++) {
        next = i + 1;
        *(long*)&prim->x0 = work->corners[i];
        *(long*)&prim->x1 = work->corners[next & 3];
        *(long*)&prim->x2 = work->lastCorners[i];
        *(long*)&prim->x3 = work->lastCorners[next & 3];
        *(s32*)&prim->r0 = color;
        setPolyF4(prim);
        setSemiTrans(prim, 1);
        addPrim(&g_cDb->ot[otz], prim);
    }
    mode = (DR_MODE*)prim;
    SetDrawMode(mode, 0, 1, 0x40, NULL);
    addPrim(&g_cDb->ot[otz], mode);
    mode++;
    g_MagicPrimBuffer = mode;
}

// Projects the four corners of the arc's cross-section at a node.
void MagicProjectArcNode(ArcWork* work, ArcNode* node, s16 width) {
    MagicRotateAboutAxis(node->angle, &work->local, &node->axis);
    work->local.t[0] = node->pos.vx;
    work->local.t[1] = node->pos.vy;
    work->local.t[2] = node->pos.vz;
    setVector(&work->points[0], 0, -width, 0);
    setVector(&work->points[1], width, 0, 0);
    setVector(&work->points[2], 0, width, 0);
    setVector(&work->points[3], -width, 0, 0);
    CompMatrix(&g_BattleWorldView.m, &work->local, &work->screen);
    gte_SetRotMatrix(&work->screen);
    gte_SetTransMatrix(&work->screen);
    gte_ldv3(&work->points[0], &work->points[1], &work->points[2]);
    gte_rtpt();
    gte_stsxy3(&work->corners[0], &work->corners[1], &work->corners[2]);
    gte_ldv0(&work->points[3]);
    gte_rtps();
    gte_stsxy(&work->corners[3]);
    gte_avsz4();
    gte_stotz(&work->otz);
}
