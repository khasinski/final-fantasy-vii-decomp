//! PSYQ=3.3 CC1=2.6.3
#include "satan_ground.h"

// The faces of the ground, sorted into the squares of a grid by where their middle is,
// so that the height of the ground under a point is found without looking at them all.
#define GRID_ROWS 14
#define GRID_COLUMNS 9
#define GRID_SQUARE 512
#define GRID_FACES 1042
#define GRID_END ((GridFace*)1)

typedef struct GridFace {
    struct GridFace* next;
    void* face;
    s32 isQuad;
} GridFace;

extern GridFace* g_MagicGrid[GRID_ROWS][GRID_COLUMNS];
extern s32 g_MagicGridCount;
extern GridFace g_MagicGridFaces[GRID_FACES];

static void* SortFacesFT3(GroundWork* work, u8* pool, u16* list) {
    ModelFaceFT3* face = (ModelFaceFT3*)(list + 2);
    s32 count = *list;
    s32 i;
    s32 x;
    s32 z;
    GridFace** square;
    GridFace* (*rows)[GRID_COLUMNS];
    s32 added;

    for (i = 0; i < count; i++, face++) {
        work->vertices[0] = *MODEL_VERTEX(pool, (u16)face->v0);
        work->vertices[1] = *MODEL_VERTEX(pool, (u16)face->v1);
        work->vertices[2] = *MODEL_VERTEX(pool, (u16)face->v2);
        x = (work->vertices[0].vx + work->vertices[1].vx + work->vertices[2].vx);
        x /= 3;
        z = (work->vertices[0].vz + work->vertices[1].vz + work->vertices[2].vz);
        z /= 3;
        x += 2184;
        z += 3696;
        x /= GRID_SQUARE;
        z /= GRID_SQUARE;
        rows = g_MagicGrid;
        square = x + rows[z];
        if (*square != GRID_END) {
            g_MagicGridFaces[g_MagicGridCount].next = *square;
        }
        added = g_MagicGridCount;
        *square = &g_MagicGridFaces[added];
        g_MagicGridFaces[added].face = face;
        g_MagicGridFaces[added].isQuad = 0;
        g_MagicGridCount = added + 1;
    }
    return face;
}

static void* SortFacesFT4(GroundWork* work, u8* pool, u16* list) {
    ModelFaceFT4* face = (ModelFaceFT4*)(list + 2);
    s32 count = *list;
    s32 i;
    s32 x;
    s32 z;
    GridFace** square;
    GridFace* (*rows)[GRID_COLUMNS];
    s32 added;

    for (i = 0; i < count; i++, face++) {
        work->vertices[0] = *MODEL_VERTEX(pool, (u16)face->v0);
        work->vertices[1] = *MODEL_VERTEX(pool, (u16)face->v1);
        work->vertices[2] = *MODEL_VERTEX(pool, (u16)face->v2);
        work->vertices[3] = *MODEL_VERTEX(pool, (u16)face->v3);
        x = (work->vertices[0].vx + work->vertices[1].vx + work->vertices[2].vx + work->vertices[3].vx);
        x /= 4;
        z = (work->vertices[0].vz + work->vertices[1].vz + work->vertices[2].vz + work->vertices[3].vz);
        z /= 4;
        x += 2184;
        z += 3696;
        x /= GRID_SQUARE;
        z /= GRID_SQUARE;
        rows = g_MagicGrid;
        square = x + rows[z];
        if (*square != GRID_END) {
            g_MagicGridFaces[g_MagicGridCount].next = *square;
        }
        added = g_MagicGridCount;
        *square = &g_MagicGridFaces[added];
        g_MagicGridFaces[added].face = face;
        g_MagicGridFaces[added].isQuad = 1;
        g_MagicGridCount = added + 1;
    }
    return face;
}

void MagicSortGround(GroundWork* work) {
    s32 i;
    s32 j;
    u8* pool;
    void* list;

    g_MagicGridCount = 0;
    for (i = 0; i < GRID_ROWS; i++) {
        for (j = 0; j < GRID_COLUMNS; j++) {
            g_MagicGrid[i][j] = GRID_END;
        }
    }
    for (i = 0; i < GRID_FACES; i++) {
        g_MagicGridFaces[i].next = GRID_END;
    }
    pool = (u8*)(work->model + 1);
    list = pool + *work->model;
    list = SortFacesFT3(work, pool, list);
    SortFacesFT4(work, pool, list);
}
