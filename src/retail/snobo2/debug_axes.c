//! PSYQ=3.5

#include <common.h>
#include <libgte.h>
#include <libgpu.h>
#include <inline_o.h>

typedef struct {
    /* 0x00 */ u8 r;
    /* 0x01 */ u8 g;
    /* 0x02 */ u8 b;
    /* 0x03 */ u8 pad;
} SnoboRgb;

extern u_long* g_SnoboOt;
extern LINE_F2* g_SnoboPrimPtr;
extern SVECTOR g_SnoboAxisVerts[6];
extern SnoboRgb g_SnoboAxisColors[3];

void SnoboDrawDebugAxes(MATRIX* mat) {
    SVECTOR v;
    s32 otz;
    LINE_F2* line;
    SVECTOR* src;
    s32 i;

    gte_SetRotMatrix(mat);
    gte_SetTransMatrix(mat);

    line = g_SnoboPrimPtr;
    src = g_SnoboAxisVerts;
    for (i = 0; i < 3; i++, line++) {
        setLineF2(line);
        line->r0 = g_SnoboAxisColors[i].r;
        line->g0 = g_SnoboAxisColors[i].g;
        line->b0 = g_SnoboAxisColors[i].b;

        v.vx = src->vx;
        v.vy = src->vy;
        v.vz = src->vz;
        src++;
        gte_ldv0(&v);
        gte_rtps();
        gte_stsxy2(&line->x0);
        gte_stszotz(&otz);

        v.vx = src->vx;
        v.vy = src->vy;
        v.vz = src->vz;
        src++;
        gte_ldv0(&v);
        gte_rtps();
        gte_stsxy2(&line->x1);
        gte_stszotz(&otz);

        addPrim(g_SnoboOt, line);
    }

    g_SnoboPrimPtr = line;
}
