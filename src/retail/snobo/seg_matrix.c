//! PSYQ=3.5

#include <common.h>
#include <libgte.h>
#include <inline_o.h>

typedef struct {
    /* 0x00 */ s16 sin;
    /* 0x02 */ s16 cos;
} SnoboSinCos;

typedef struct {
    /* 0x000 */ u8 pad000[0x374];
} SnoboSegTemplate;

typedef struct {
    /* 0x00 */ u8 pad00[0x08];
    /* 0x08 */ u8* segTypeIds;
    /* 0x0C */ u8 pad0C[0x0C];
    /* 0x18 */ s16* segYaws;
} SnoboCourse;

typedef struct {
    /* 0x00 */ u8 pad00[0x18];
    /* 0x18 */ s32 camOriginX;
    /* 0x1C */ s32 camOriginY;
    /* 0x20 */ s32 camOriginZ;
    /* 0x24 */ s16 segIdx;
    /* 0x26 */ u8 pad26[0x12];
    /* 0x38 */ SnoboCourse* course;
    /* 0x3C */ SnoboSegTemplate* curTmpl;
    /* 0x40 */ VECTOR* segPos;
    /* 0x44 */ MATRIX worldMat;
    /* 0x64 */ MATRIX localMat;
    /* 0x84 */ MATRIX camMat;
} SnoboSegDrawCtx;

extern SnoboSinCos g_SnoboSinCosTable[];
extern SnoboSegTemplate g_SnoboSegTemplates[];

void SnoboSetupSegMatrix(SnoboSegDrawCtx* ctx) {
    SnoboSinCos* sc;
    s32 yaw;
    s16 sinVal;
    s16 cosVal;
    MATRIX* localMat;
    MATRIX* worldMat;
    MATRIX* camMat;

    yaw = ctx->course->segYaws[ctx->segIdx];
    sc = &g_SnoboSinCosTable[yaw & 0xFFF];
    sinVal = sc->sin;
    cosVal = sc->cos;
    ctx->localMat.m[1][1] = 0x1000;
    ctx->localMat.m[0][1] = 0;
    ctx->localMat.m[1][0] = 0;
    ctx->localMat.m[1][2] = 0;
    ctx->localMat.m[2][1] = 0;
    ctx->localMat.m[0][2] = sinVal;
    ctx->localMat.m[0][0] = cosVal;
    ctx->localMat.m[2][0] = -sinVal;
    ctx->localMat.m[2][2] = cosVal;

    ctx->localMat.t[0] = ctx->segPos->vx - ctx->camOriginX;
    ctx->localMat.t[1] = ctx->segPos->vy - ctx->camOriginY;
    ctx->localMat.t[2] = ctx->segPos->vz - ctx->camOriginZ;

    camMat = &ctx->camMat;
    localMat = &ctx->localMat;

    gte_SetRotMatrix(camMat);
    gte_ldclmv(&localMat->m[0][0]);
    gte_rtir();
    worldMat = &ctx->worldMat;
    gte_stclmv(&worldMat->m[0][0]);
    gte_ldclmv(&ctx->localMat.m[0][1]);
    gte_rtir();
    gte_stclmv(&ctx->worldMat.m[0][1]);
    gte_ldclmv(&ctx->localMat.m[0][2]);
    gte_rtir();
    gte_stclmv(&ctx->worldMat.m[0][2]);
    gte_SetTransMatrix(camMat);
    gte_ldlv0(&ctx->localMat.t[0]);
    gte_rt();
    gte_stlvl(&ctx->worldMat.t[0]);

    gte_SetRotMatrix(worldMat);
    gte_SetTransMatrix(worldMat);

    ctx->curTmpl = &g_SnoboSegTemplates[ctx->course->segTypeIds[ctx->segIdx]];
}
