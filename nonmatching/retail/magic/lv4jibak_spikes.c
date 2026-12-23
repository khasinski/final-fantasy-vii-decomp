//! PSYQ=3.3 CC1=2.6.3
#include "lv4jibak.h"

// Thin triangles shoot out in all directions from where the arc begins now.
void MagicDrawArcSpikes(ArcWork* work, MagicArc* arc) {
    POLY_G3* prim;
    s32 length;
    s32 first;
    s32 i;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    prim = g_MagicPrimBuffer;
    first = arc->first;
    for (i = 0; i < 40; i++) {
        work->vectors[0].vx = rand() % 0x1000 - 0x800;
        work->vectors[0].vy = -(rand() % 0x800);
        work->vectors[0].vz = rand() % 0x1000 - 0x800;
        work->vectors[1].vx = -work->vectors[0].vy - work->vectors[0].vz;
        work->vectors[1].vy = work->vectors[0].vx - work->vectors[0].vz;
        work->vectors[1].vz = work->vectors[0].vx + work->vectors[0].vy;
        VectorNormal(&work->vectors[0], &work->vectors[0]);
        VectorNormal(&work->vectors[1], &work->vectors[1]);
        length = rand() % 180 + 400;
        work->points[0] = arc->nodes[first].pos;
        work->points[0].vx += (length * work->vectors[0].vx) >> 12;
        work->points[0].vy += (length * work->vectors[0].vy) >> 12;
        work->points[0].vz += (length * work->vectors[0].vz) >> 12;
        length >>= 3;
        work->points[1] = arc->nodes[first].pos;
        work->points[1].vx += (length * work->vectors[1].vx) >> 12;
        work->points[1].vy += (length * work->vectors[1].vy) >> 12;
        work->points[1].vz += (length * work->vectors[1].vz) >> 12;
        work->otz = RotTransPers3(&work->points[0], &work->points[1], &arc->nodes[first].pos, (long*)&prim->x0,
                                  (long*)&prim->x1, (long*)&prim->x2, (long*)&work->p, (long*)&work->flag);
        *(s32*)&prim->r0 = 0x02030A;
        *(s32*)&prim->r1 = work->vectors[0].vx & 0x1F1F3F;
        *(s32*)&prim->r2 = 0x0E0E24;
        setPolyG3(prim);
        setSemiTrans(prim, 1);
        addPrim(&g_cDb->ot[work->otz >> 2], prim);
        prim++;
    }
    g_MagicPrimBuffer = prim;
}
