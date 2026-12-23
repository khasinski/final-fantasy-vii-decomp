//! PSYQ=3.3 CC1=2.6.3
// The sprites of the Midgar Zolom.
#include "world_private.h"

typedef struct {
    struct WorldTriangle* tri;
    s16 x;
    s16 z;
} WorldStoredTriangle;

#define NUM_SEGMENTS 12
#define SEGMENT_SIZE 15

#define ABS(x) ((x) <= 0 ? -(x) : (x))

void WmRotateVectorByYAngle(SVECTOR* vector, s16 angle);
s32 WmIsPcEntityModelInMask(s32 mask);
s32 WorldIsPlayerOnChocobo(void);
s32 WmGetPcEntityTerrainId(void);

typedef struct {
    u16 x;
    u16 z;
    s16 angle;
    s16 height;
} WorldZolomPoint;

#define TRAIL_SIZE 48
#define STEP 100
#define MAP_X 0x34000 // corner of the marsh
#define MAP_Z 0x20000

extern WorldZolomPoint g_WorldZolomTrail[TRAIL_SIZE];
extern WorldZolomPoint* g_WorldZolomHead;
extern s16 g_WorldZolomAngle;
extern POLY_FT4 g_WorldZolomPrims[2][NUM_SEGMENTS];
extern s16 g_WorldZolomTurnFrames;
extern s16 g_WorldZolomTurn;
extern s32 g_WorldZolomHit;
extern s32 g_WorldZolomActive;
extern s32 g_WorldZolomPassed;
extern WorldStoredTriangle g_WorldZolomTriangles[6];

// Four frames for the head, four for the tail and one for all segments between them
void WorldZolomInit(void) {
    s32 i;
    s32 j;
    POLY_FT4* prim;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < NUM_SEGMENTS; j++) {
            prim = &g_WorldZolomPrims[i][j];
            prim->r0 = prim->g0 = prim->b0 = 128;
            setPolyFT4(prim);
            prim->clut = j < 4 ? getClut(64, 488 - j) : j >= 8 ? getClut(64, 492 - j) : getClut(64, 484);
            prim->tpage = getTPage(0, 0, 960, 0);
            prim->u2 = j < 4 ? (7 - j) * 16 : j >= 8 ? (11 - j) * 16 : 48;
            prim->v0 = prim->v1 = 224;
            prim->u2 = prim->u0 = prim->u2; // the second store is in the original
            prim->v2 = prim->v3 = prim->v0 + SEGMENT_SIZE;
            prim->u1 = prim->u3 = prim->u0 + SEGMENT_SIZE;
        }
    }
    g_WorldZolomTurnFrames = g_WorldZolomTurn = 0;
    g_WorldZolomHit = g_WorldZolomActive = g_WorldZolomPassed = 0;
    for (i = 5; i >= 0; i--) {
        g_WorldZolomTriangles[i].tri = NULL;
    }
}

// Moves the head one step. It turns towards a chocobo in the marsh, otherwise it wanders
void WorldZolomMove(void) {
    SVECTOR step;
    VECTOR player;
    WorldZolomPoint* next;
    s16 turn;
    s16 distance;
    s16 other;

    step.vx = step.vy = 0;
    step.vz = STEP;
    WmRotateVectorByYAngle(&step, g_WorldZolomAngle);
    next = g_WorldZolomHead + 1;
    if (next >= &g_WorldZolomTrail[TRAIL_SIZE]) {
        next = g_WorldZolomTrail;
    }
    next->x = g_WorldZolomHead->x + step.vx;
    next->z = g_WorldZolomHead->z + step.vz;
    next->angle = g_WorldZolomAngle;
    if ((WmIsPcEntityModelInMask(7) || WorldIsPlayerOnChocobo()) && WmGetPcEntityTerrainId() == 7) {
        WmGetPosFromPcEntity(&player);
        player.vx -= MAP_X;
        player.vz -= MAP_Z;
        distance = ABS(next->x - player.vx) + ABS(next->z - player.vz);
        turn = distance > 300 ? 300000 / distance : 0;

        step.vx = step.vy = 0;
        step.vz = STEP;
        WmRotateVectorByYAngle(&step, turn + g_WorldZolomAngle);
        other = ABS(g_WorldZolomHead->x + step.vx - player.vx) + ABS(g_WorldZolomHead->z + step.vz - player.vz);
        if (other < distance) {
            next->x = g_WorldZolomHead->x + step.vx;
            next->z = g_WorldZolomHead->z + step.vz;
            next->angle = turn + g_WorldZolomAngle;
        }

        step.vx = step.vy = 0;
        step.vz = STEP;
        WmRotateVectorByYAngle(&step, g_WorldZolomAngle - turn);
        other = ABS(g_WorldZolomHead->x + step.vx - player.vx) + ABS(g_WorldZolomHead->z + step.vz - player.vz);
        if (other < distance) {
            next->x = g_WorldZolomHead->x + step.vx;
            next->z = g_WorldZolomHead->z + step.vz;
            next->angle = g_WorldZolomAngle - turn;
        }
        g_WorldZolomAngle = next->angle;
    } else if (g_WorldZolomTurnFrames-- <= 0) {
        g_WorldZolomTurnFrames = (WmRandom() + 64) >> 2;
        g_WorldZolomTurn = (WmRandom() - 128) >> 2;
    }
    g_WorldZolomHead = next;
    g_WorldZolomAngle += g_WorldZolomTurn;
    if (g_WorldZolomAngle < 0) {
        g_WorldZolomAngle += 4096;
    } else if (g_WorldZolomAngle >= 4096) {
        g_WorldZolomAngle -= 4096;
    }
}
