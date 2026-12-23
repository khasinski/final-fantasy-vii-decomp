//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

#define SPARK_COUNT 100
#define SPARKS ((TifaSpark*)g_MagicTexEnd)

typedef struct {
    s16 active;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 red; // added to the colour
    s16 size;
} TifaSpark;

// How many sparks to throw out, and how fast.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 size;
    s16 speed;
    s16 spawnFrames;
    s16 spawnCount; // in one frame
    s16 pad14[2];
    s16 duration;
    s16 sparkDuration;
    s16 pad1C[2];
} TifaSparkEffect;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR direction; // pad: how far the ray turns when it follows its side
    SVECTOR side;
    s16 width;
    s16 widthStep;
    s16 length;
    s16 lengthStep;
    s16 duration;
    s16 follow;
} TifaRayEffect;

typedef union {
    TifaSparkEffect sparks;
    TifaRayEffect ray;
} TifaEffect;

extern TifaEffect g_BattleEffectSlots[];

// Discs that fly from a hit in all directions and become smaller.
void MagicDrawHitSparks(void) {
    TifaDrawCtx* ctx = TIFA_CTX;
    TifaSparkEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor].sparks;
    s32 i;
    s32 j;
    s32 size;
    s32 value;
    s32 depth;
    s32 color;

    ctx->u.disc.center = 0x523020;
    ctx->u.disc.edge = 0x100402;
    for (i = 0; i < SPARK_COUNT; i++) {
        if (SPARKS[i].active) {
            depth = BattleSetBillboardMatrix(&SPARKS[i].pos, SPARKS[i].size, -(SPARKS[i].size >> 3))->t[2];
            color = SPARKS[i].red + ctx->u.disc.center;
            if (depth > 0) {
                MagicDrawDiscFan(ctx, 8, color, ctx->u.disc.edge);
            }
            if (!g_BattlePaused) {
                SPARKS[i].pos.vx += SPARKS[i].velocity.vx;
                SPARKS[i].pos.vy += SPARKS[i].velocity.vy;
                SPARKS[i].pos.vz += SPARKS[i].velocity.vz;
                SPARKS[i].size -= SPARKS[i].frame * 2;
                if (SPARKS[i].frame >= effect->sparkDuration) {
                    SPARKS[i].active = 0;
                }
                SPARKS[i].frame++;
            }
        }
    }
    if (!g_BattlePaused) {
        if (effect->frame >= effect->duration) {
            effect->startFrame = EFFECT_DONE;
        }
        if (effect->frame < effect->spawnFrames) {
            size = effect->size * 16;
            for (i = 0; i < effect->spawnCount; i++) {
                for (j = 0; j < SPARK_COUNT; j++) {
                    if (!SPARKS[j].active) {
                        break;
                    }
                }
                if (j >= SPARK_COUNT) {
                    break;
                }
                SPARKS[j].active = 1;
                SPARKS[j].frame = 0;
                SPARKS[j].pos = effect->pos;
                ctx->direction.vx = rand() % 4096 - 2048;
                ctx->direction.vy = rand() % 4096 - 2048;
                ctx->direction.vz = rand() % 4096 - 2048;
                VectorNormal(&ctx->direction, &ctx->direction);
                value = effect->speed + rand() % (effect->speed >> 1);
                SPARKS[j].velocity.vx = (value * ctx->direction.vx) >> 12;
                SPARKS[j].velocity.vy = (value * ctx->direction.vy) >> 12;
                SPARKS[j].velocity.vz = (value * ctx->direction.vz) >> 12;
                SPARKS[j].red = rand() % 48;
                value = rand() % 2048 + 2560;
                SPARKS[j].size = (size * value) >> 12;
            }
        }
        effect->frame++;
    }
}

// A ray of light, a triangle that turns about its own direction.
void MagicDrawHitRay(void) {
    SVECTOR tip;
    SVECTOR corner;
    VECTOR axis;
    MATRIX matrix;
    long p;
    long flag;
    TifaRayEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor].ray;
    POLY_G3* prim;
    s32 otz;
    s32 length;

    length = effect->length;
    tip.vx = g_MagicBurstPos.vx + ((length * effect->direction.vx) >> 12);
    tip.vy = g_MagicBurstPos.vy + ((length * effect->direction.vy) >> 12);
    tip.vz = g_MagicBurstPos.vz + ((length * effect->direction.vz) >> 12);
    length = effect->width;
    corner.vx = tip.vx + ((length * effect->side.vx) >> 12);
    corner.vy = tip.vy + ((length * effect->side.vy) >> 12);
    corner.vz = tip.vz + ((length * effect->side.vz) >> 12);
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    prim = g_MagicPrimBuffer;
    otz = RotAverage3(&g_MagicBurstPos, &tip, &corner, (long*)&prim->x0, (long*)&prim->x1, (long*)&prim->x2, &p, &flag);
    if (otz > 0) {
        *(u32*)&prim->r0 = 0xA08080;
        *(u32*)&prim->r1 = *(u32*)&prim->r2 = 0x40404;
        setlen(prim, 6);
        setcode(prim, 0x32);
        addPrim(&g_cDb->ot[otz >> 2], prim);
        prim++;
    }
    g_MagicPrimBuffer = prim;
    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < effect->duration >> 1) {
            effect->width += effect->widthStep;
        } else {
            effect->width -= effect->widthStep;
        }
        effect->length += effect->lengthStep;
        axis.vx = effect->direction.vx;
        axis.vy = effect->direction.vy;
        axis.vz = effect->direction.vz;
        MagicRotateAboutAxis(rand() % 60 + 30, &matrix, &axis);
        ApplyMatrixSV(&matrix, &effect->side, &effect->side);
        if (effect->follow) {
            length = effect->direction.pad;
            tip.vx += (length * effect->side.vx) >> 12;
            tip.vy += (length * effect->side.vy) >> 12;
            tip.vz += (length * effect->side.vz) >> 12;
            tip.vx -= g_MagicBurstPos.vx;
            tip.vy -= g_MagicBurstPos.vy;
            tip.vz -= g_MagicBurstPos.vz;
            VectorNormalSS(&tip, &effect->direction);
        }
        effect->frame++;
    }
}
