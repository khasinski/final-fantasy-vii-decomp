//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "draw.h"
#include <inline_o.h>

#ifdef SNOW_SECOND_COURSE
#define SNOW_POST_MODEL 0xAF
#else
#define SNOW_POST_MODEL 0xE6
#endif

typedef struct {
    /* 0x00 */ s16 courseId;
    /* 0x02 */ s16 segment;
    /* 0x04 */ u32 pad04;
    /* 0x08 */ SnowTile* tile;
    /* 0x0C */ MATRIX mat;
} SnowDrawnTile;

typedef struct {
    /* 0x00 */ MATRIX mat;
    /* 0x20 */ s16 xformMode;
    /* 0x22 */ s16 objIdx;
    /* 0x24 */ u32 drawMode;
    /* 0x28 */ u32 flags;
} SnoboTmdQueueItem;

extern SnowDrawnTile g_SnoboVisibleProps[];
extern SnoboTmdQueueItem g_SnoboTmdQueue[];
extern s16 g_SnoboTmdQueueCount;
extern s16 g_SnowFencePosts[6]; // vertices with a post at both sides of the course

static inline void SnowQueueModel(MATRIX* mat, s32 model, u32 drawMode) {
    SnoboTmdQueueItem* item = &g_SnoboTmdQueue[g_SnoboTmdQueueCount++];

    item->mat = *mat;
    item->xformMode = 0;
    item->objIdx = model;
    item->drawMode = drawMode;
    item->flags = 0;
}

// Drawn with the matrix of the model before it.
static inline void SnowQueueSubModel(s32 model) {
    SnoboTmdQueueItem* item = &g_SnoboTmdQueue[g_SnoboTmdQueueCount++];

    item->xformMode = 2;
    item->objIdx = model;
    item->drawMode = 0;
    item->flags = 0;
}

// Queues the models that belong to the drawn tiles. Tiles without any get a
// row of posts at each side.
void SnowQueueTileModels(SnowDrawWork* work) {
    SnowDrawnTile* drawn;
    SVECTOR* vert;
    SnoboTmdQueueItem* item;
    u32 models;
    s32 count;
    s32 i;

    drawn = g_SnoboVisibleProps;
    count = work->tileCount;
    while (--count != -1) {
        work->mat = drawn->mat;
        models = g_SnowCourses[drawn->courseId].models[drawn->segment];
        if (models) {
            SnowQueueModel(&work->mat, models & 0xFF, 0);
            for (models >>= 8; models; models >>= 8) {
                SnowQueueSubModel(models & 0xFF);
            }
        } else {
            work->local.t[0] = work->mat.t[0];
            work->local.t[1] = work->mat.t[1];
            work->local.t[2] = work->mat.t[2];
            for (i = 0; i < 6; i++) {
                vert = &drawn->tile->verts[g_SnowFencePosts[i]];
                work->vector.vx = vert->vx;
                work->vector.vy = vert->vy;
                work->vector.vz = vert->vz;
                gte_SetRotMatrix(&work->mat);
                gte_ldv0(&work->vector);
                gte_rtv0();
                gte_stlvnl(work->mat.t);
                work->mat.t[0] += work->local.t[0];
                work->mat.t[1] += work->local.t[1];
                work->mat.t[2] += work->local.t[2];
                item = &g_SnoboTmdQueue[g_SnoboTmdQueueCount++];
                item->mat = work->mat;
                item->xformMode = 0;
                item->objIdx = SNOW_POST_MODEL;
                item->drawMode = 2;
                item->flags = 0;
            }
        }
        drawn++;
    }
}
