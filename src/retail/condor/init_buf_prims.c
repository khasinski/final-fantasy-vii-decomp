//! PSYQ=3.3

#include <common.h>
#include <libgpu.h>
#include <libgte.h>

typedef struct {
    /* 0x00 */ DR_MODE drMode;
    /* 0x0C */ POLY_F4 poly[2];
    /* 0x3C */ SVECTOR verts[4];
} CondorShadow;

typedef struct {
    /* 0x0000 */ u8 pad0000[0x4070];
    /* 0x4070 */ SPRT_16 sprites[300];
    /* 0x5330 */ SPRT_16 tiles[294];
    /* 0x6590 */ DR_MODE drModes[8];
    /* 0x65F0 */ u8 pad65F0[0x198];
    /* 0x6788 */ CondorShadow shadow;
    /* 0x67E4 */ POLY_F3 debugPolys[4];
    /* 0x6834 */ POLY_FT4 expPolys[8];
    /* 0x6974 */ POLY_FT4 cursorPoly;
    /* 0x699C */ LINE_F2 lineF2;
    /* 0x69AC */ u8 pad69AC[0x10];
} CondorFrameBuf;

typedef struct {
    /* 0x00 */ POLY_G3 poly[2];
    /* 0x38 */ u8 pad38[0x18];
} CondorUnitTri;

typedef struct {
    /* 0x0000 */ CondorUnitTri tris[52];
    /* 0x1040 */ u32 pad1040;
} CondorUnitMesh;

typedef struct {
    /* 0x00 */ POLY_GT3 poly[2];
    /* 0x50 */ u8 pad50[0x18];
} CondorFxTri;

typedef struct {
    /* 0x0000 */ CondorFxTri tris[52];
    /* 0x1520 */ u32 pad1520;
} CondorFxMesh;

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u8 pad02[0x76];
} CondorUnit;

typedef struct {
    /* 0x00 */ u8 pad00[0x08];
    /* 0x08 */ u8 step;
    /* 0x09 */ u8 timer;
    /* 0x0A */ u8 pad0A[0x06];
} CondorExplosion;

typedef struct {
    /* 0x00 */ s16 active;
    /* 0x02 */ u8 pad02[0x06];
} CondorProjSlot;

extern s16 g_CondorUnk15308;
extern s16 g_CondorUnk15304;
extern s16 g_CondorUnk15300;
extern CondorUnitMesh g_CondorUnitMeshes[70];
extern CondorUnit g_CondorUnits[70];
extern CondorFxMesh g_CondorFxMeshes[3];
extern CondorExplosion g_CondorExplosions[8];
extern s32 g_CondorCurZ;
extern CondorProjSlot g_CondorProjSlots[16];

void CondorInitBufPrims(CondorFrameBuf* buf, u16 tpage, u16 clut, s16 bufIdx) {
    SPRT_16* sp;
    s32 i;
    s32 j;
    u16 tp;

    g_CondorUnk15308 = 0x60;
    g_CondorUnk15304 = 0;
    g_CondorUnk15300 = 0;

    tp = GetTPage(1, 0, 0x140, 0);
    SetDrawMode(&buf->drModes[0], 0, 0, tp, 0);
    tp = GetTPage(1, 0, 0x1C0, 0);
    SetDrawMode(&buf->drModes[1], 0, 0, tp, 0);
    tp = GetTPage(1, 0, 0x140, 0x100);
    SetDrawMode(&buf->drModes[2], 0, 0, tp, 0);
    tp = GetTPage(1, 0, 0x1C0, 0x100);
    SetDrawMode(&buf->drModes[3], 0, 0, tp, 0);
    tp = GetTPage(1, 0, 0x240, 0);
    SetDrawMode(&buf->drModes[4], 0, 0, tp, 0);
    tp = GetTPage(1, 0, 0x2C0, 0);
    SetDrawMode(&buf->drModes[5], 0, 0, tp, 0);
    tp = GetTPage(1, 0, 0x240, 0x100);
    SetDrawMode(&buf->drModes[6], 0, 0, tp, 0);
    tp = GetTPage(1, 0, 0x2C0, 0x100);
    SetDrawMode(&buf->drModes[7], 0, 0, tp, 0);

    sp = buf->tiles;
    for (i = 0; i < 14; i++) {
        for (j = 0; j < 21; j++) {
            SetSprt16(sp);
            SetSemiTrans(sp, 0);
            sp->clut = GetClut(0, 0x1F0);
            sp->u0 = 0;
            sp->v0 = 0;
            sp->r0 = 0;
            sp->g0 = 0;
            sp->b0 = 0;
            sp++;
        }
    }

    {
        CondorUnit* unit = g_CondorUnits;
        for (i = 0; i < 70; i++) {
            CondorUnitTri* tri = g_CondorUnitMeshes[i].tris;
            for (j = 0; j < 52; j++, tri++) {
                POLY_G3* p = &tri->poly[bufIdx];
                SetPolyG3(p);
                SetSemiTrans(p, 0);
            }
            unit->flags = 0;
            unit++;
        }
    }

    for (i = 0; i < 3; i++) {
        CondorFxTri* tri = g_CondorFxMeshes[i].tris;
        for (j = 0; j < 52; j++, tri++) {
            POLY_GT3* p = &tri->poly[bufIdx];
            SetPolyGT3(p);
            SetSemiTrans(p, 1);
            p->u2 = 0x20;
            p->u1 = 0x20;
            p->u0 = 0x20;
            p->v2 = 0x10;
            p->v1 = 0x10;
            p->v0 = 0x10;
            p->tpage = GetTPage(0, 1, 0x340, 0);
            p->clut = GetClut(0x340, 0xF1);
        }
    }

    sp = buf->sprites;
    for (j = 0; j < 300; j++) {
        SetSprt16(sp);
        SetShadeTex(sp, 1);
        sp->r0 = 0xFF;
        sp->g0 = 0xFF;
        sp->b0 = 0xFF;
        sp++;
    }

    {
        POLY_FT4* p = buf->expPolys;
        CondorExplosion* exp = g_CondorExplosions;
        for (j = 0; j < 8; j++, exp++) {
            exp->step = 0xFF;
            exp->timer = 0;
            SetPolyFT4(p);
            SetShadeTex(p, 0);
            SetSemiTrans(p, 0);
            p->r0 = 0x80;
            p->g0 = 0x80;
            p->b0 = 0x80;
            p->tpage = GetTPage(0, 0, 0x340, 0);
            p->clut = GetClut(0x340, 0xF1);
            p->u0 = 0;
            p->v0 = 0;
            p->u1 = 0x3F;
            p->v1 = 0;
            p->u2 = 0;
            p->v2 = 0x20;
            p->u3 = 0x3F;
            p->v3 = 0x20;
            p++;
        }

        p = &buf->cursorPoly;
        SetPolyFT4(p);
        SetShadeTex(p, 0);
        SetSemiTrans(p, 1);
        buf->cursorPoly.r0 = 0x80;
        buf->cursorPoly.g0 = 0x80;
        buf->cursorPoly.b0 = 0x80;
        buf->cursorPoly.tpage = GetTPage(0, 0, 0x380, 0);
        buf->cursorPoly.clut = GetClut(0x380, 0xF2);
        buf->cursorPoly.u0 = 0;
        buf->cursorPoly.v0 = 0x30;
        buf->cursorPoly.u1 = 0x5F;
        buf->cursorPoly.v1 = 0x30;
        buf->cursorPoly.u2 = 0;
        buf->cursorPoly.v2 = 0x70;
        buf->cursorPoly.u3 = 0x5F;
        buf->cursorPoly.v3 = 0x70;
    }

    {
        CondorShadow* sh = &buf->shadow;
        POLY_F4* shPoly = &sh->poly[bufIdx];
        SetPolyF4(shPoly);
        SetShadeTex(shPoly, 0);
        SetSemiTrans(shPoly, 1);
        shPoly->r0 = 0x40;
        shPoly->g0 = 0x40;
        shPoly->b0 = 0x40;

        buf->shadow.verts[0].vx = -32;
        buf->shadow.verts[0].vy = -8;
        buf->shadow.verts[1].vx = 32;
        buf->shadow.verts[1].vy = -8;
        buf->shadow.verts[2].vx = -32;
        buf->shadow.verts[2].vy = 8;
        buf->shadow.verts[3].vx = 32;
        buf->shadow.verts[3].vy = 8;
        buf->shadow.verts[0].vz = g_CondorCurZ;
        buf->shadow.verts[1].vz = g_CondorCurZ;
        buf->shadow.verts[2].vz = g_CondorCurZ;
        buf->shadow.verts[3].vz = g_CondorCurZ;

        tp = GetTPage(0, 2, 0x350, 0x10);
        SetDrawMode(&sh->drMode, 0, 0, tp, 0);
    }

    for (i = 15; i >= 0; i--) {
        g_CondorProjSlots[i].active = 0;
    }

    SetLineF2(&buf->lineF2);
    SetShadeTex(&buf->lineF2, 0);
    SetSemiTrans(&buf->lineF2, 1);
    buf->lineF2.r0 = 0;
    buf->lineF2.g0 = 0;
    buf->lineF2.b0 = 0;
    buf->lineF2.x0 = 0;
    buf->lineF2.x1 = 0x200;
    buf->lineF2.y1 = 0x200;
    buf->lineF2.y0 = 0x200;

    for (j = 0; j < 4; j++) {
        SetPolyF3(&buf->debugPolys[j]);
        SetShadeTex(&buf->debugPolys[j], 0);
        SetSemiTrans(&buf->debugPolys[j], 1);
        switch (j) {
            case 0:
                buf->debugPolys[0].r0 = 0xC0;
                buf->debugPolys[0].g0 = 0xC0;
                buf->debugPolys[0].b0 = 0xC0;
                break;
            case 1:
                buf->debugPolys[1].r0 = 0x60;
                buf->debugPolys[1].g0 = 0x10;
                buf->debugPolys[1].b0 = 0x10;
                break;
            case 2:
                buf->debugPolys[2].r0 = 0x10;
                buf->debugPolys[2].g0 = 0x60;
                buf->debugPolys[2].b0 = 0x10;
                break;
            case 3:
                buf->debugPolys[3].r0 = 0x10;
                buf->debugPolys[3].g0 = 0x60;
                buf->debugPolys[3].b0 = 0x60;
                break;
        }
    }
}
