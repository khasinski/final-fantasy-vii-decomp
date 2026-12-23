//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "../../../src/retail/submar/submar.h"
#include "../../../src/retail/submar/gte.h"

<<<<<<<< HEAD:nonmatching/retail/submar/player_rot.c
// NONMATCHING: the later versions have every value of the three rotations in t4 to t6; the compiler takes v0, a2
// and a3 (41 lines differ, 7 without the registers, 4 bytes shorter). It matches only with variables pinned to these
// registers. The Japanese version is the same code with registers of the compiler (src/retail/submar/player_rot.c),
// so the registers were probably fixed by hand between the two versions.
// Makes the axes of the submarine from its three angles. The rotations are those of SubRotTorpedo.
void SubRotPlayer(SVECTOR* rot, MATRIX* axes) {
    u32 value;
    u32 cosine;
    u32 sine;
========
#ifdef RETAIL_JP // the later versions: nonmatching/retail/submar/player_rot.c
// Makes the axes of the submarine from its three angles. The rotations are those of SubRotTorpedo.
void SubRotPlayer(SVECTOR* rot, MATRIX* axes) {
>>>>>>>> claude2/gaps-mini:src/retail/submar/player_rot.c
    s32 unused;

    {
        u32 entry;
        u32 sine;
        u32 cosine;

        entry = SUB_SINCOS(rot->vx);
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
        u32 sine;
        u32 cosine;

        entry = SUB_SINCOS(rot->vz);
        sine = entry & 0xFFFF;
        cosine = entry >> 16;
        entry = cosine | (sine << 16);
        gte_mtc2(entry, 0);
        gte_mtc2(0, 1);
        gte_rtv0();
        sine = -sine;
        cosine <<= 16;
        sine &= 0xFFFF;
        entry = cosine | sine;
        gte_mtc2(entry, 2);
        gte_mtc2(0, 3);
        gte_mtc2(0, 4);
        gte_mtc2(0x1000, 5);
        gte_rtnext(GTE_RTV1, 0, 1);
        gte_rtnext(GTE_RTV2, 2, 3);
        gte_rtnext("", 4, 5);
    }
    {
        u32 entry;
        u32 sine;
        u32 cosine;

        entry = SUB_SINCOS(rot->vy);
        sine = entry & 0xFFFF;
        entry >>= 16;
        cosine = entry;
        gte_ctc2(cosine, 0);
        gte_ctc2(sine, 1);
        gte_ctc2(0x1000, 2);
        sine = -sine;
        sine &= 0xFFFF;
        gte_ctc2(sine, 3);
        gte_ctc2(cosine, 4);
        gte_rtv0();
        gte_rtstore(GTE_RTV1, axes, 0, 2, 4);
        gte_rtstore(GTE_RTV2, axes, 8, 10, 12);
        gte_rtstore("", axes, 16, 18, 20);
    }
}
#endif
