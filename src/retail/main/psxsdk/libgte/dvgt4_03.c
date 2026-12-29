//! PSYQ=4.0
// Provenance: written here from the disassembly, see docs/sdk-sources.md.
#include "tmd_divide.h"

PACKET* GsTMDdivTNG4(TMD_P_TNG4* prim, SVECTOR* vertices, PACKET* packet, u_long count, u_long shift, GsOT* ot, DIVPOLYGON4* div) {
    long p;
    u_short otz;
    long flag;
    u_long i;
    RVECTOR* r0 = &div->r0;
    RVECTOR* r1 = &div->r1;
    RVECTOR* r2 = &div->r2;
    RVECTOR* r3 = &div->r3;
    CRVECTOR4* cr = div->cr;

    cr->r0 = r0;
    cr->r1 = r1;
    cr->r2 = r2;
    cr->r3 = r3;
    for (i = 0; i < count; prim++, i++) {
        r0->v = vertices[prim->v0];
        r1->v = vertices[prim->v1];
        r2->v = vertices[prim->v2];
        r3->v = vertices[prim->v3];
        if (RotAverageNclip4(&r0->v, &r1->v, &r2->v, &r3->v, SXY(r0), SXY(r1), SXY(r2), SXY(r3), &p, (long*)&otz, &flag) > 0) {
            ReadSZfifo4(&r0->sz, &r1->sz, &r2->sz, &r3->sz);
            div->ot = (u_long*)&ot->org[(otz - ot->offset) >> shift];
            div->rgbc.cd = GsTON << 1 | (prim->cd & 0xFE);
            div->clut = prim->clut;
            div->tpage = prim->tpage;
            WORD(r0->c) = WORD(prim->c0);
            WORD(r1->c) = WORD(prim->c1);
            WORD(r2->c) = WORD(prim->c2);
            WORD(r3->c) = WORD(prim->c3);
            WORD(r0->uv) = WORD(prim->tu0);
            WORD(r1->uv) = WORD(prim->tu1);
            WORD(r2->uv) = WORD(prim->tu2);
            WORD(r3->uv) = WORD(prim->tu3);
            packet = RCpolyGT4A(packet, div, 0, cr);
        }
    }
    return packet;
}
