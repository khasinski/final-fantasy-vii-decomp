//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"
#include "gte.h"

// Makes a rotation matrix from three angles with the table of sines and cosines of the executable.
void SubRotMatrix(SVECTOR* rot, MATRIX* mat) {
    s32 unused; // only takes its place on the stack, as in the original

    {
        u32 entry;
        s32 sine;
        s32 cosine;

        entry = g_SubSinCos[(rot->vx + 0x1000) & 0xFFF];
        cosine = entry >> 16;
        sine = entry & 0xFFFF;
        gte_ctc2(0x1000, 0);
        gte_ctc2(0, 1);
        entry = (-sine << 16) | cosine;
        gte_ctc2(entry, 2);
        entry = sine << 16;
        gte_ctc2(entry, 3);
        gte_ctc2(cosine, 4);
    }
    {
        u32 entry;
        s32 sine;
        s32 cosine;

        entry = g_SubSinCos[(rot->vy + 0x1000) & 0xFFF];
        cosine = entry >> 16;
        sine = entry & 0xFFFF;
        entry = -sine;
        gte_mtc2(cosine, 0);
        gte_mtc2(entry, 1);
        gte_rtv0();
        gte_mtc2(0x10000000, 2);
        gte_mtc2(0, 3);
        gte_mtc2(sine, 4);
        gte_mtc2(cosine, 5);
        gte_rtnext(GTE_RTV1, 0, 1);
        gte_rtnext(GTE_RTV2, 2, 3);
        gte_rtnext("", 4, 5);
    }
    {
        u32 entry;
        s32 sine;
        s32 cosine;

        entry = g_SubSinCos[(rot->vz + 0x1000) & 0xFFF];
        cosine = entry >> 16;
        sine = entry & 0xFFFF;
        entry = (-sine << 16) | cosine;
        gte_ctc2(entry, 0);
        entry = sine << 16;
        gte_ctc2(entry, 1);
        gte_ctc2(cosine, 2);
        gte_ctc2(0, 3);
        gte_ctc2(0x1000, 4);
        gte_rtv0();
        gte_rtstore(GTE_RTV1, mat, 0, 6, 12);
        gte_rtstore(GTE_RTV2, mat, 2, 8, 14);
        gte_rtstore("", mat, 4, 10, 16);
    }
}
