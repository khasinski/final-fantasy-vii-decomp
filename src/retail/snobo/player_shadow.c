//! PSYQ=3.5

#include <common.h>
#include <libgte.h>
#include <inline_o.h>

typedef struct {
    /* 0x00 */ s16 sin;
    /* 0x02 */ s16 cos;
} SnoboSinCos;

typedef struct {
    /* 0x00 */ u8 state;
    /* 0x01 */ u8 pad01[0x0B];
    /* 0x0C */ s32 groundY;
    /* 0x10 */ u8 pad10[0x0C];
    /* 0x1C */ s32 posY;
    /* 0x20 */ u8 pad20[0x30];
    /* 0x50 */ SVECTOR rot;
    /* 0x58 */ u8 pad58[0x12];
    /* 0x6A */ u16 shadowYaw;
    /* 0x6C */ u8 pad6C[0x34];
    /* 0xA0 */ s32 shadowX;
    /* 0xA4 */ s32 shadowY;
    /* 0xA8 */ s32 shadowZ;
} SnoboPlayerShadow;

typedef struct {
    /* 0x00 */ u8 pad00[0x40];
    /* 0x40 */ MATRIX mat;
} SnoboShadowWork;

typedef struct {
    /* 0x00 */ MATRIX mat;
    /* 0x20 */ s16 xformMode;
    /* 0x22 */ s16 objIdx;
    /* 0x24 */ u32 drawMode;
    /* 0x28 */ u32 flags;
} SnoboTmdQueueItem;

extern u8 g_SnoboShadowVisible;
extern SnoboPlayerShadow g_SnoboPlayer;
extern s16 g_SnoboShadowHeights[];
extern SnoboSinCos g_SnoboSinCosTable[];
extern VECTOR g_SnoboCamOrigin;
extern MATRIX g_SnoboCamMat;
extern SnoboTmdQueueItem g_SnoboTmdQueue[];
extern s16 g_SnoboTmdQueueCount;

void SnoboDrawPlayerShadow(SnoboShadowWork* work) {
    s16 h;
    s16 minH;
    SnoboSinCos* sc;
    s16 sinVal;
    s16 cosVal;
    SnoboTmdQueueItem* item;
    MATRIX* mat;

    h = (g_SnoboPlayer.groundY - g_SnoboPlayer.posY) >> 12;
    if (g_SnoboShadowVisible != 0) {
        if (h <= 0) {
            g_SnoboShadowVisible = 0;
        }
    } else {
        minH = g_SnoboShadowHeights[g_SnoboPlayer.state];
        if (minH != 0 && minH < h) {
            g_SnoboShadowVisible = 1;
        }
    }

    if (g_SnoboShadowVisible == 0) {
        return;
    }

    mat = &work->mat;
    RotMatrixZYX(&g_SnoboPlayer.rot, mat);
    sc = &g_SnoboSinCosTable[g_SnoboPlayer.shadowYaw & 0xFFF];
    sinVal = sc->sin;
    cosVal = sc->cos;
    work->mat.m[0][1] = 0;
    work->mat.m[1][0] = 0;
    work->mat.m[1][1] = 0x1000;
    work->mat.m[1][2] = 0;
    work->mat.m[2][1] = 0;
    work->mat.m[0][2] = sinVal;
    work->mat.m[0][0] = cosVal;
    work->mat.m[2][0] = -sinVal;
    work->mat.m[2][2] = cosVal;
    work->mat.t[0] = g_SnoboPlayer.shadowX;
    work->mat.t[1] = (g_SnoboPlayer.groundY >> 12) - g_SnoboCamOrigin.vy;
    work->mat.t[2] = g_SnoboPlayer.shadowZ;

    gte_SetRotMatrix(&g_SnoboCamMat);
    gte_ldclmv(&mat->m[0][0]);
    gte_rtir();
    gte_stclmv(&mat->m[0][0]);
    gte_ldclmv(&work->mat.m[0][1]);
    gte_rtir();
    gte_stclmv(&work->mat.m[0][1]);
    gte_ldclmv(&work->mat.m[0][2]);
    gte_rtir();
    gte_stclmv(&work->mat.m[0][2]);
    gte_SetTransMatrix(&g_SnoboCamMat);
    gte_ldlv0(&work->mat.t[0]);
    gte_rt();
    gte_stlvl(&work->mat.t[0]);

    item = &g_SnoboTmdQueue[g_SnoboTmdQueueCount++];
    item->mat = work->mat;
    item->objIdx = 0x110;
    item->drawMode = 3;
    item->xformMode = 0;
    item->flags = 2;
}
