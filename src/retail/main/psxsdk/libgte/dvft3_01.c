//! PSYQ=4.0
// Provenance: written here from the disassembly, see docs/sdk-sources.md.
#include "tmd_divide.h"

PACKET* GsTMDdivTF3LFG(TMD_P_TF3* prim, SVECTOR* vertices, SVECTOR* normals, PACKET* packet, u_long count, u_long shift, GsOT* ot, DIVPOLYGON3* div) {
    u_long color;
    u_short otz;
    long flag, p;
    u_long i;
    RVECTOR* r0 = &div->r0;
    RVECTOR* r1 = &div->r1;
    RVECTOR* r2 = &div->r2;
    CRVECTOR3* cr = div->cr;

    color = 0x24808080;
    cr->r0 = r0;
    cr->r1 = r1;
    cr->r2 = r2;
    for (i = 0; i < count; prim++, i++) {
        r0->v = vertices[prim->v0];
        r1->v = vertices[prim->v1];
        r2->v = vertices[prim->v2];
        if (!(prim->flag & TMD_BOTH_SIDES)) {
            if (RotAverageNclipColorDpq3(&r0->v, &r1->v, &r2->v, &normals[prim->n0], &normals[prim->n0], &normals[prim->n0], (CVECTOR*)&color, SXY(r0), SXY(r1), SXY(r2), &div->rgbc, &r1->c, &r2->c, (long*)&otz, &flag) > 0) {
                ReadSZfifo3(&r0->sz, &r1->sz, &r2->sz);
                div->ot = (u_long*)&ot->org[(otz - ot->offset) >> shift];
                div->rgbc.cd = prim->cd | GsTON << 1;
                div->clut = prim->clut;
                div->tpage = prim->tpage;
                WORD(r0->uv) = WORD(prim->tu0);
                WORD(r1->uv) = WORD(prim->tu1);
                WORD(r2->uv) = WORD(prim->tu2);
                packet = RCpolyFT3A(packet, div, 0, cr);
            }
        } else {
            otz = RotAverage3(&r0->v, &r1->v, &r2->v, SXY(r0), SXY(r1), SXY(r2), &p, &flag);
            NormalColorDpq3(&normals[prim->n0], &normals[prim->n0], &normals[prim->n0], (CVECTOR*)&color, p, &div->rgbc, &r1->c, &r2->c);
            ReadSZfifo3(&r0->sz, &r1->sz, &r2->sz);
            div->ot = (u_long*)&ot->org[(otz - ot->offset) >> shift];
            div->rgbc.cd = prim->cd | GsTON << 1;
            div->clut = prim->clut;
            div->tpage = prim->tpage;
            WORD(r0->uv) = WORD(prim->tu0);
            WORD(r1->uv) = WORD(prim->tu1);
            WORD(r2->uv) = WORD(prim->tu2);
            packet = RCpolyFT3A(packet, div, 0, cr);
        }
    }
    return packet;
}
