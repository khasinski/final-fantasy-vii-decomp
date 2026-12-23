//! PSYQ=3.5

#include <common.h>
#include <libgte.h>
#include <inline_o.h>

#ifndef gte_stsz3c
#define gte_stsz3c(r1)                                                                                                 \
    {                                                                                                                  \
        __asm__ volatile("move  $12,%0" : : "r"(r1) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("swc2  $17,0($12)" : : : "$12", "$13", "$14", "$15", "memory");                               \
        __asm__ volatile("swc2  $18,4($12)" : : : "$12", "$13", "$14", "$15", "memory");                               \
        __asm__ volatile("swc2  $19,8($12)" : : : "$12", "$13", "$14", "$15", "memory");                               \
    }
#endif

typedef struct {
    /* 0x000 */ s16 type;
    /* 0x002 */ u16 pad002[3];
    /* 0x008 */ SVECTOR verts[49];
    /* 0x190 */ u32 row0Colors[7];
    /* 0x1AC */ u32 bodyColors[42];
    /* 0x254 */ u8 pad254[0x120];
} SnoboSegTemplate;

typedef struct {
    /* 0x000 */ u8 pad000[0x3C];
    /* 0x03C */ SnoboSegTemplate* curTmpl;
    /* 0x040 */ u8 pad040[0x64];
    /* 0x0A4 */ u32 colors[49];
    /* 0x168 */ u8 pad168[0x34];
    /* 0x19C */ u32 sxy[49];
    /* 0x260 */ u8 pad260[0x3C];
    /* 0x29C */ u32 sz[49];
} SnoboSegWork;

void SnoboSubdivideRow(SnoboSegWork* work);

s32 SnoboTransformSegVertsStitch(SnoboSegWork* work, u32* prevSxy, u32* prevSz, u32* prevColors) {
    u32* sxyDst;
    u32* szDst;
    u32* colorDst;
    SVECTOR* v;
    u32* colorSrc;
    s32 n;

    sxyDst = work->sxy;
    szDst = work->sz;
    colorDst = work->colors;
    for (n = 7; --n != -1;) {
        *sxyDst++ = *prevSxy++;
        *szDst++ = *prevSz++;
        *colorDst++ = *prevColors++;
    }

    v = &work->curTmpl->verts[7];
    n = 42;
    do {
        gte_ldv3(&v[0], &v[1], &v[2]);
        gte_rtpt();
        gte_stsxy3(&sxyDst[0], &sxyDst[1], &sxyDst[2]);
        gte_stsz3c(szDst);
        n -= 3;
        v += 3;
        sxyDst += 3;
        szDst += 3;
    } while (n > 0);

    colorSrc = work->curTmpl->bodyColors;
    for (n = 42; --n != -1;) {
        *colorDst++ = *colorSrc++;
    }

    if (work->curTmpl->type == 3) {
        SnoboSubdivideRow(work);
    }
    return 0;
}
