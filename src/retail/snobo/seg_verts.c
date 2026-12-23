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
    /* 0x00 */ s16 segCount;
    /* 0x02 */ u8 pad02;
    /* 0x03 */ u8 prevCourseIdx;
    /* 0x04 */ u32 pad04;
    /* 0x08 */ u8* segTypeIds;
    /* 0x0C */ u8 pad0C[0x14];
} SnoboCourse;

typedef struct {
    /* 0x000 */ u8 pad000[0x24];
    /* 0x024 */ s16 segIdx;
    /* 0x026 */ u8 pad026[0x12];
    /* 0x038 */ SnoboCourse* course;
    /* 0x03C */ SnoboSegTemplate* curTmpl;
    /* 0x040 */ u8 pad040[0x64];
    /* 0x0A4 */ u32 colors[49];
    /* 0x168 */ u8 pad168[0x34];
    /* 0x19C */ u32 sxy[49];
    /* 0x260 */ u8 pad260[0x3C];
    /* 0x29C */ u32 sz[49];
} SnoboSegWork;

extern SnoboCourse g_SnoboCourses[];
extern SnoboSegTemplate g_SnoboSegTemplates[];

void SnoboSubdivideRow(SnoboSegWork* work);

void SnoboTransformSegVerts(SnoboSegWork* work) {
    u32* sxyDst;
    u32* szDst;
    SVECTOR* v;
    s32 n;
    s32 prevSeg;
    u32* colorSrc;
    s32 i;
    u32* colorDst;

    sxyDst = work->sxy;
    szDst = work->sz;
    v = work->curTmpl->verts;
    n = 49;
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

    prevSeg = work->segIdx - 1;
    if (prevSeg < 0) {
        u8 prevCourse = work->course->prevCourseIdx;
        if (prevCourse == 0xFF) {
            colorSrc = work->curTmpl->row0Colors;
        } else {
            SnoboCourse* c = &g_SnoboCourses[prevCourse];
            colorSrc = &g_SnoboSegTemplates[c->segTypeIds[c->segCount - 1]].bodyColors[38];
        }
    } else {
        colorSrc = &g_SnoboSegTemplates[work->course->segTypeIds[prevSeg]].bodyColors[38];
    }

    colorDst = work->colors;
    for (i = 7; --i != -1;) {
        *colorDst++ = *colorSrc++;
    }
    colorSrc = work->curTmpl->bodyColors;
    for (i = 42; --i != -1;) {
        *colorDst++ = *colorSrc++;
    }

    if (work->curTmpl->type == 3) {
        SnoboSubdivideRow(work);
    }
}
