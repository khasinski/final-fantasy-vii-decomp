//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"
#include "gte.h"

// Makes the matrix of a model from its three angles and the view. Nothing calls it.
void SubRotInView(SVECTOR* rot, MATRIX* mat) {
    s32 unused;

    s32 s3;
    u32 e1;
    s32 s2;
    s32 c2;
    s32 s1;
    s32 n;
    s32 c1;
    u32 e2;
    u32 e3;
    s32 c3;

    e1 = SUB_SINCOS(rot->vx);
    c1 = e1 >> 16;
    n = e1 & 0xFFFF;
    gte_ctc2(0x1000, 0);
    gte_ctc2(0, 1);
    e2 = (-n) << 16;
    c2 = e2 | c1;
    gte_ctc2(c2, 2);
    e1 = n << 16;
    gte_ctc2(e1, 3);
    gte_ctc2(c1, 4);
    e2 = SUB_SINCOS(rot->vz);
    s3 = e2 >> 16;
    e3 = e2 & 0xFFFF;
    s2 = s3 | (e3 << 16);
    gte_mtc2(s2, 0);
    gte_mtc2(0, 1);
    e3 = -e3;
    c1 = s3 << 16;
    s1 = e3 & 0xFFFF;
    c2 = c1 | s1;
    gte_mtc2(c2, 2);
    gte_mtc2(0, 3);
    gte_mtc2(0, 4);
    gte_mtc2(0x1000, 5);
    gte_rtv0();
    gte_rtnext(GTE_RTV1, 0, 1);
    gte_rtnext(GTE_RTV2, 2, 3);
    gte_rtnext("", 4, 5);
    e1 = SUB_SINCOS(rot->vy);
    c3 = e1 >> 16;
    n = e1 & 0xFFFF;
    gte_ctc2(c3, 0);
    gte_ctc2(n, 1);
    gte_ctc2(0x1000, 2);
    n = -n;
    s1 = n & 0xFFFF;
    gte_ctc2(s1, 3);
    gte_ctc2(c3, 4);
    gte_rtv0();
        gte_rtnext(GTE_RTV1, 0, 1);
        gte_rtnext(GTE_RTV2, 2, 3);
        gte_rtnext("", 4, 5);
    gte_SetRotMatrix(&g_SubViewMatrix);
    gte_rtv0();
    gte_rtstore(GTE_RTV1, mat, 0, 6, 12);
    gte_rtstore(GTE_RTV2, mat, 2, 8, 14);
    gte_rtstore("", mat, 4, 10, 16);
}
