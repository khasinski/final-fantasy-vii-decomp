//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"
#include "gte.h"

// Makes the axes of the submarine from its three angles. The rotations are those of SubRotTorpedo.
#ifdef RETAIL_JP
void SubRotPlayer(SVECTOR* rot, MATRIX* axes) {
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
#else
// The later versions have every value of the three rotations in t4 to t6, where the Japanese one has the registers of
// the compiler. No asm macro explains that: with the rotations as asm the first load of the table and the stack frame
// are lost, so the compiler itself loaded into t4. It also loads 0x1000 three times, where a free variable shares one.
void SubRotPlayer(SVECTOR* rot, MATRIX* axes) {
    register u32 value __asm__("$12");
    register u32 cosine __asm__("$13");
    register u32 sine __asm__("$14");

    value = SUB_SINCOS(rot->vx);
    cosine = value >> 16;
    sine = value & 0xFFFF;
    value = 0x1000;
    gte_ctc2(value, 0);
    gte_ctc2(0, 1);
    value = -sine;
    value <<= 16;
    value |= cosine;
    gte_ctc2(value, 2);
    value = sine << 16;
    gte_ctc2(value, 3);
    gte_ctc2(cosine, 4);

    value = SUB_SINCOS(rot->vz);
    cosine = value >> 16;
    sine = value & 0xFFFF;
    value = sine << 16;
    value = cosine | value;
    gte_mtc2(value, 0);
    gte_mtc2(0, 1);
    gte_rtv0();
    sine = -sine;
    cosine <<= 16;
    value = sine & 0xFFFF;
    value = cosine | value;
    gte_mtc2(value, 2);
    gte_mtc2(0, 3);
    value = 0x1000;
    gte_mtc2(0, 4);
    gte_mtc2(value, 5);
    gte_rtnext(GTE_RTV1, 0, 1);
    gte_rtnext(GTE_RTV2, 2, 3);
    gte_rtnext("", 4, 5);

    value = SUB_SINCOS(rot->vy);
    cosine = value >> 16;
    sine = value & 0xFFFF;
    gte_ctc2(cosine, 0);
    gte_ctc2(sine, 1);
    value = 0x1000;
    gte_ctc2(value, 2);
    sine = -sine;
    sine &= 0xFFFF;
    gte_ctc2(sine, 3);
    gte_ctc2(cosine, 4);
    gte_rtv0();
    gte_rtstore(GTE_RTV1, axes, 0, 2, 4);
    gte_rtstore(GTE_RTV2, axes, 8, 10, 12);
    gte_rtstore("", axes, 16, 18, 20);
}
#endif
