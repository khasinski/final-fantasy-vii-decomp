//! PSYQ=3.3
//! GUIDE: PSYQ=4.0
// Provenance: psyz (decomp/src/libgpu/prim.c), see docs/sdk-sources.md.

#include <common.h>
#include <libgte.h>
#include <libgpu.h>

u_short GetTPage(int tp, int abr, int x, int y) {
    return (GetGraphType() == 1 || GetGraphType() == 2)
               ? ((((tp) & 0x3) << 9) | (((abr) & 0x3) << 7) | (((y) & 0x300) >> 3) | (((x) & 0x3FF) >> 6))
               : ((((tp) & 0x3) << 7) | (((abr) & 0x3) << 5) | (((y) & 0x100) >> 4) | (((x) & 0x3FF) >> 6) |
                  (((y) & 0x200) << 2));
}

u_short GetClut(int x, int y) {
    return getClut(x, y);
}

void DumpTPage(u_short tpage) {
    if (GetGraphType() == 1 || GetGraphType() == 2) {
        GPU_printf("tpage: (%d,%d,%d,%d)\n", (tpage >> 9) & 3, (tpage >> 7) & 3, (tpage << 6) & 0x7C0,
                   (tpage << 3) & 0x300);
    } else {
        GPU_printf("tpage: (%d,%d,%d,%d)\n", (tpage >> 7) & 3, (tpage >> 5) & 3, (tpage << 6) & 0x7C0,
                   ((tpage << 4) & 0x100) + ((tpage >> 2) & 0x200));
    }
}

void DumpClut(u_short clut) {
    GPU_printf("clut: (%d,%d)\n", (clut & 0x3F) << 4, clut >> 6);
}

void* NextPrim(void* p) {
    return nextPrim(p);
}
int IsEndPrim(void* p) {
    return isendprim(p);
}
void AddPrim(void* ot, void* p) {
    addPrim(ot, p);
}
void AddPrims(void* ot, void* p0, void* p1) {
    addPrims(ot, p0, p1);
}
void CatPrim(void* p0, void* p1) {
    catPrim(p0, p1);
}
void TermPrim(void* p) {
    termPrim(p);
}
void SetSemiTrans(void* p, int abe) {
    setSemiTrans(p, abe);
}
void SetShadeTex(void* p, int tge) {
    setShadeTex(p, tge);
}
void SetPolyF3(POLY_F3* p) {
    setPolyF3(p);
}
void SetPolyFT3(POLY_FT3* p) {
    setPolyFT3(p);
}
void SetPolyG3(POLY_G3* p) {
    setPolyG3(p);
}
void SetPolyGT3(POLY_GT3* p) {
    setPolyGT3(p);
}
void SetPolyF4(POLY_F4* p) {
    setPolyF4(p);
}
void SetPolyFT4(POLY_FT4* p) {
    setPolyFT4(p);
}
void SetPolyG4(POLY_G4* p) {
    setPolyG4(p);
}
void SetPolyGT4(POLY_GT4* p) {
    setPolyGT4(p);
}
void SetSprt8(SPRT_8* p) {
    setSprt8(p);
}
void SetSprt16(SPRT_16* p) {
    setSprt16(p);
}
void SetSprt(SPRT* p) {
    setSprt(p);
}
void SetTile1(TILE_1* p) {
    setTile1(p);
}
void SetTile8(TILE_8* p) {
    setTile8(p);
}
void SetTile16(TILE_16* p) {
    setTile16(p);
}
void SetTile(TILE* p) {
    setTile(p);
}
void SetLineF2(LINE_F2* p) {
    setLineF2(p);
}
void SetLineG2(LINE_G2* p) {
    setLineG2(p);
}
void SetLineF3(LINE_F3* p) {
    setLineF3(p);
}
void SetLineG3(LINE_G3* p) {
    setlen(p, 7);
    setcode(p, 0x58);
    p->pad = 0x55555555;
}
void SetLineF4(LINE_F4* p) {
    setLineF4(p);
}
void SetLineG4(LINE_G4* p) {
    setlen(p, 9);
    setcode(p, 0x5c);
    p->pad = 0x55555555;
}

#ifdef RETAIL_GUIDE
void SetDrawTPage(DR_TPAGE* p, int dfe, int dtd, int tpage) {
    setlen(p, 1);
    p->code[0] = (GetGraphType() == 1 || GetGraphType() == 2)
                     ? ((dtd ? 0xE1000800 : 0xE1000000) | (dfe ? 0x1000 : 0) | (tpage & 0x27FF))
                     : ((dtd ? 0xE1000200 : 0xE1000000) | (dfe ? 0x400 : 0) | (tpage & 0x9FF));
}

void SetDrawMove(DR_MOVE* p, RECT* rect, int x, int y) {
    int len = 5;
    if (!rect->w || !rect->h) {
        len = 0;
    }
    setlen(p, len);
    p->code[0] = 0x01000000;
    p->code[1] = 0x80000000;
    p->code[2] = *(int*)&rect->x;
    p->code[3] = (y << 0x10) | (x & 0xFFFF);
    p->code[4] = *(int*)&rect->w;
}

void SetDrawLoad(DR_LOAD* p, RECT* rect) {
    int pixel_count = (rect->w * rect->h + 1) / 2;
    int len = pixel_count + 4;
    if (pixel_count < 0 || pixel_count > 12) {
        len = 0;
    }
    setlen(p, len);
    p->code[0] = 0xA0000000;
    p->code[1] = *(int*)&rect->x;
    p->code[2] = *(int*)&rect->w;
    p->code[len - 1] = 0x01000000;
}

int MargePrim(void* p0, void* p1) {
    int newLen = getlen(p0) + getlen(p1) + 1;
    if (newLen > 16)
        return -1;
    setlen(p0, newLen);
    *(u_long*)p1 = 0;
    return 0;
}
#else
void SetBlockFill(BLK_FILL* p) {
    setlen(p, 3);
    setcode(p, 2);
}

void SetDrawMove(DR_MOVE* p, RECT* rect, int x, int y) {
    setlen(p, 5);
    setcode(p, 1);
    p->code[1] = 0x80000000;
}

int MargePrim(void* p0, void* p1) {
    int newLen = getlen(p0) + getlen(p1) + 1;
    if (newLen > 32)
        return -1;
    setlen(p0, newLen);
    return 0;
}
#endif

void DumpDrawEnv(DRAWENV* env) {
    GPU_printf("clip (%3d,%3d)-(%d,%d)\n", env->clip.x, env->clip.y, env->clip.w, env->clip.h);
    GPU_printf("ofs  (%3d,%3d)\n", env->ofs[0], env->ofs[1]);
    GPU_printf("tw   (%d,%d)-(%d,%d)\n", env->tw.x, env->tw.y, env->tw.w, env->tw.h);
    GPU_printf("dtd   %d\n", env->dtd);
    GPU_printf("dfe   %d\n", env->dfe);
    if (GetGraphType() == 1 || GetGraphType() == 2) {
        GPU_printf("tpage: (%d,%d,%d,%d)\n", (env->tpage >> 9) & 3, (env->tpage >> 7) & 3, (env->tpage << 6) & 0x7C0,
                   (env->tpage << 3) & 0x300);
    } else {
        GPU_printf("tpage: (%d,%d,%d,%d)\n", (env->tpage >> 7) & 3, (env->tpage >> 5) & 3, (env->tpage << 6) & 0x7C0,
                   ((env->tpage << 4) & 0x100) + ((env->tpage >> 2) & 0x200));
    }
}

void DumpDispEnv(DISPENV* env) {
    GPU_printf("disp   (%3d,%3d)-(%d,%d)\n", env->disp.x, env->disp.y, env->disp.w, env->disp.h);
    GPU_printf("screen (%3d,%3d)-(%d,%d)\n", env->screen.x, env->screen.y, env->screen.w, env->screen.h);
    GPU_printf("isinter %d\n", env->isinter);
    GPU_printf("isrgb24 %d\n", env->isrgb24);
}
