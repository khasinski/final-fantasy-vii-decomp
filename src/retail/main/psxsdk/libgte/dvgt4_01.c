//! PSYQ=4.0
// Provenance: written here from the disassembly, see docs/sdk-sources.md.
#include "tmd_divide.h"

PACKET* GsTMDdivTG4LFG(TMD_P_TG4* prim, SVECTOR* vertices, SVECTOR* normals, PACKET* packet, u_long count, u_long shift, GsOT* ot, DIVPOLYGON4* div) {
    u_long color;
    u_short otz;
    long flag, p;
    u_long i;
    RVECTOR* r0 = &div->r0;
    RVECTOR* r1 = &div->r1;
    RVECTOR* r2 = &div->r2;
    RVECTOR* r3 = &div->r3;
    CRVECTOR4* cr = div->cr;

    color = 0x3C808080;
    cr->r0 = r0;
    cr->r1 = r1;
    cr->r2 = r2;
    cr->r3 = r3;
    for (i = 0; i < count; prim++, i++) {
        r0->v = vertices[prim->v0];
        r1->v = vertices[prim->v1];
        r2->v = vertices[prim->v2];
        r3->v = vertices[prim->v3];
        if (RotAverageNclipColorDpq3_1(&r0->v, &r1->v, &r2->v, &normals[prim->n0], &normals[prim->n1], &normals[prim->n2], (CVECTOR*)&color, SXY(r0), SXY(r1), SXY(r2), &r0->c, &r1->c, &r2->c, (long*)&otz, &flag) > 0) {
            RotTransPers(&r3->v, SXY(r3), &p, &flag);
            ReadSZfifo4(&r0->sz, &r1->sz, &r2->sz, &r3->sz);
            NormalColorDpq(&normals[prim->n3], (CVECTOR*)&color, p, &r3->c);
            div->ot = (u_long*)&ot->org[(otz - ot->offset) >> shift];
            div->rgbc.cd = prim->cd | GsTON << 1;
            div->clut = prim->clut;
            div->tpage = prim->tpage;
            WORD(r0->uv) = WORD(prim->tu0);
            WORD(r1->uv) = WORD(prim->tu1);
            WORD(r2->uv) = WORD(prim->tu2);
            WORD(r3->uv) = WORD(prim->tu3);
            packet = RCpolyGT4A(packet, div, 0, cr);
        }
    }
    return packet;
}
