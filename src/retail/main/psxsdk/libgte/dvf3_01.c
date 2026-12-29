//! PSYQ=4.0
// Provenance: written here from the disassembly, see docs/sdk-sources.md.
#include "tmd_divide.h"

PACKET* GsTMDdivF3LFG(TMD_P_F3* prim, SVECTOR* vertices, SVECTOR* normals, PACKET* packet, u_long count, u_long shift, GsOT* ot, DIVPOLYGON3* div) {
    u_short otz;
    long flag;
    u_long i;
    RVECTOR* r0 = &div->r0;
    RVECTOR* r1 = &div->r1;
    RVECTOR* r2 = &div->r2;
    CRVECTOR3* cr = div->cr;

    cr->r0 = r0;
    cr->r1 = r1;
    cr->r2 = r2;
    for (i = 0; i < count; prim++, i++) {
        r0->v = vertices[prim->v0];
        r1->v = vertices[prim->v1];
        r2->v = vertices[prim->v2];
        if (RotAverageNclipColorDpq3(&r0->v, &r1->v, &r2->v, &normals[prim->n0], &normals[prim->n0], &normals[prim->n0], &prim->c, SXY(r0), SXY(r1), SXY(r2), &div->rgbc, &r1->c, &r2->c, (long*)&otz, &flag) > 0) {
            ReadSZfifo3(&r0->sz, &r1->sz, &r2->sz);
            div->ot = (u_long*)&ot->org[(otz - ot->offset) >> shift];
            div->rgbc.cd = prim->cd | GsTON << 1;
            packet = RCpolyF3A(packet, div, 0, cr);
        }
    }
    return packet;
}
