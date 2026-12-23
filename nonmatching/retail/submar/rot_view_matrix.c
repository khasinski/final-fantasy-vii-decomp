//! PSYQ=3.3 CC1=2.7.2 COMM=true
#include "gte.h"
#include "submar.h"

// The matrix of a rotation in front of the rotation of the view.
void SubRotViewMatrix(SVECTOR* rot, MATRIX* mat) {
    s32 unused;
    u32 entry;
    s32 s1;
    s32 s2;
    s32 s3;
    u32 e3;
    s32 c3;
    s32 n3;
    s32 c1;
    s32 c2;

    entry = SUB_SINCOS(rot->vx);
    c1 = entry >> 16;
    s1 = entry & 0xFFFF;
    gte_ctc2(0x1000, 0);
    gte_ctc2(0, 1);
    entry = (-s1 << 16) | c1;
    gte_ctc2(entry, 2);
    entry = s1 << 16;
    gte_ctc2(entry, 3);
    gte_ctc2(c1, 4);

    entry = SUB_SINCOS(rot->vz);
    s2 = entry & 0xFFFF;
    c2 = entry >> 16;
    entry = c2 | (s2 << 16);
    gte_mtc2(entry, 0);
    gte_mtc2(0, 1);
    s2 = -s2;
    c2 <<= 16;
    s2 &= 0xFFFF;
    entry = c2 | s2;
    gte_mtc2(entry, 2);
    gte_mtc2(0, 3);
    gte_mtc2(0, 4);
    gte_mtc2(0x1000, 5);
    gte_rtv0();
    gte_rtnext(GTE_RTV1, 0, 1);
    gte_rtnext(GTE_RTV2, 2, 3);
    gte_rtnext("", 4, 5);

    e3 = SUB_SINCOS(rot->vy);
    c3 = e3 >> 16;
    s3 = e3 & 0xFFFF;
    gte_ctc2(c3, 0);
    gte_ctc2(s3, 1);
    gte_ctc2(0x1000, 2);
    n3 = -s3 & 0xFFFF;
    gte_ctc2(n3, 3);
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
