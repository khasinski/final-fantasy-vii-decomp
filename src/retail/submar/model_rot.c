//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"
#include "gte.h"

// Makes the matrix of a model from its three angles and the view. Nothing in the module calls it.
void SubRotInView(SVECTOR* rot, MATRIX* mat) {
    s32 unused; // only takes its place on the stack, as in the original
    u32 entry;
    s32 value;
    s32 low;
    s32 sine;
    s32 cosine;
    s32 sineZ;
    u32 cosineZ;
    s32 cosineY;

    entry = SUB_SINCOS(rot->vx);
    cosine = entry >> 16;
    sine = entry & 0xFFFF;
    gte_ctc2(0x1000, 0);
    gte_ctc2(0, 1);
    value = (-sine << 16) | cosine;
    gte_ctc2(value, 2);
    value = sine << 16;
    gte_ctc2(value, 3);
    gte_ctc2(cosine, 4);

    entry = SUB_SINCOS(rot->vz);
    cosineZ = entry >> 16;
    sineZ = entry & 0xFFFF;
    value = cosineZ | (sineZ << 16);
    gte_mtc2(value, 0);
    gte_mtc2(0, 1);
    sineZ = -sineZ;
    cosine = cosineZ << 16;
    low = sineZ & 0xFFFF;
    value = cosine | low;
    gte_mtc2(value, 2);
    gte_mtc2(0, 3);
    gte_mtc2(0, 4);
    gte_mtc2(0x1000, 5);
    gte_rtv0();
    gte_rtnext(GTE_RTV1, 0, 1);
    gte_rtnext(GTE_RTV2, 2, 3);
    gte_rtnext("", 4, 5);

    entry = SUB_SINCOS(rot->vy);
    sine = entry & 0xFFFF;
    cosineY = entry >> 16;
    gte_ctc2(cosineY, 0);
    gte_ctc2(sine, 1);
    gte_ctc2(0x1000, 2);
    sine = -sine;
    low = sine & 0xFFFF;
    gte_ctc2(low, 3);
    gte_ctc2(cosineY, 4);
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
