//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include "../snobo/models.h"
#include "../snobo/tmd.h"
#include "ghost.h"
#include "../snobo/snow.h"
#include "../snobo/yaw.h"

#ifdef RETAIL_JP
#define SNOW_GHOST_BYTES 0x20000
#define SNOW_GHOST_SHOWN() (g_SnowGhostStyle < 2)
#define SNOW_GHOST_MODEL(style) (style)
#else
#define SNOW_GHOST_BYTES 0x1A000
#define SNOW_GHOST_SHOWN() (g_SnowGhostStyle)
#define SNOW_GHOST_MODEL(style) ((style) - 1)
#endif

#define SNOW_GHOST_WORK ((SnowWork*)SNOW_SCRATCH)

// Each ghost is drawn with two models.
s16 g_SnowGhostModels[2][2] = {
    {SNOW_MODEL_SNOWBOARDER_2, SNOW_MODEL_SNOWBOARDER},
    {SNOW_MODEL_SLEIGHER_2, SNOW_MODEL_SLEIGHER},
};
#ifndef RETAIL_JP
s16 g_SnowGhostBlinkModels[4] = {
    SNOW_MODEL_THIRD_GHOST_2, SNOW_MODEL_THIRD_GHOST_2 + 2, SNOW_MODEL_THIRD_GHOST_2 + 1, SNOW_MODEL_THIRD_GHOST_2 + 2,
};
#endif

static inline void SnowCopyWords(s32* dst, s32* src, s32 count) {
    while (--count != -1) {
        *dst++ = *src++;
    }
}

// Keeps the run that has just ended as the best one.
void SnowSaveGhost(void) {
    SnowGhost* ghost = &g_SnowGhosts[g_SnowCourseChoice];

    ghost->valid = 1;
    ghost->frameCount = g_SnowGhosts[0].frame;
#ifndef RETAIL_JP
    ghost->time = g_SnowRunTime;
#endif
    SnowCopyWords((s32*)ghost->frames, (s32*)g_SnowGhosts[0].frames, SNOW_GHOST_BYTES / 4);
}

void SnowRecordGhostFrame(void) {
    SnowGhostFrame* frame;
    s32 value;

    if (g_SnowCourseChoice && g_SnowRunActive && (value = g_SnowGhosts[0].frame) < SNOW_GHOST_FRAMES) {
        frame = &g_SnowGhosts[0].frames[value];
        g_SnowGhosts[0].frame = value + 1;
        value = g_SnowRider.position.vx;
        frame->x[0] = value >> 24;
        frame->x[1] = value >> 16;
        frame->x[2] = value >> 8;
        value = g_SnowRider.position.vy;
        frame->y[0] = value >> 24;
        frame->y[1] = value >> 16;
        frame->y[2] = value >> 8;
        value = g_SnowRider.position.vz;
        frame->z[0] = value >> 24;
        frame->z[1] = value >> 16;
        frame->z[2] = value >> 8;
        value = g_SnowRider.tilt.vx;
        frame->pitch[0] = value >> 8;
        frame->pitch[1] = value;
        value = g_SnowRider.heading;
        frame->heading[0] = value >> 8;
        frame->heading[1] = value;
        value = g_SnowRider.tilt.vz;
        frame->roll[0] = value >> 8;
        frame->roll[1] = value;
    }
}

static inline void SnowQueueGhost(MATRIX* mat, s32 kind) {
    SnowTmdQueueItem* first = &g_SnowTmdQueue[g_SnowTmdQueueCount++];
    SnowTmdQueueItem* second;

    first->mat = *mat;
    first->xformMode = SNOW_XFORM_FULL;
    first->objIdx = g_SnowGhostModels[kind][0];
    first->drawMode = SNOW_DRAW_G3_SEMI_TRANS;
    first->flags = 0;
    second = &g_SnowTmdQueue[g_SnowTmdQueueCount++];
    second->xformMode = SNOW_XFORM_KEEP;
    second->objIdx = g_SnowGhostModels[kind][1];
    second->drawMode = SNOW_DRAW_G3_SEMI_TRANS;
    second->flags = 0;
}

// Draws the rider of the best run where he was at this moment.
void SnowUpdateGhost(void) {
    SnowWork* work;
    SVECTOR unused; // the original reserves this space, though the angles are in the work area
    SnowGhost* ghost;
    SnowGhostFrame* data;
    s32 style;
    s32 value; // the frame, then a coordinate

    if (!g_SnowCourseChoice) {
        return;
    }
    ghost = &g_SnowGhosts[g_SnowCourseChoice];
    if (!ghost->valid) {
        return;
    }
    work = SNOW_GHOST_WORK;
    value = ghost->frame;
    if (g_SnowRunActive && value + 1 < ghost->frameCount) {
        ghost->frame = ++value;
    }
    if (value < 0 || !SNOW_GHOST_SHOWN()) {
        return;
    }
    data = &ghost->frames[value];
    work->local.vx = (data->pitch[0] << 8) | data->pitch[1];
    work->local.vy = 0;
    work->local.vz = (data->roll[0] << 8) | data->roll[1];
    RotMatrixYXZ(&work->local, &work->matrix);
    SnowYawMatrixAt(g_SnowSinCos[((data->heading[0] << 8) | data->heading[1]) & 0xFFF], &work->matrix2);
    MulMatrix0(&work->matrix, &work->matrix2, &work->matrix);
    value = (data->x[0] << 24) | (data->x[1] << 16) | (data->x[2] << 8);
    work->matrix.t[0] = (value >> 12) - g_SnowViewOrigin.x;
    value = (data->y[0] << 24) | (data->y[1] << 16) | (data->y[2] << 8);
    work->matrix.t[1] = (value >> 12) - g_SnowViewOrigin.y;
    value = (data->z[0] << 24) | (data->z[1] << 16) | (data->z[2] << 8);
    work->matrix.t[2] = (value >> 12) - g_SnowViewOrigin.z;
    CompMatrix(&g_SnowCamMat, &work->matrix, &work->matrix);
#ifdef RETAIL_JP
    SnowQueueGhost(&work->matrix, g_SnowGhostStyle);
#else
    style = g_SnowGhostStyle;
    if (style < 3) {
        SnowQueueGhost(&work->matrix, style - 1);
    } else {
        SnowTmdQueueItem* first = &g_SnowTmdQueue[g_SnowTmdQueueCount++];
        SnowTmdQueueItem* second;

        first->mat = work->matrix;
        first->xformMode = SNOW_XFORM_FULL;
        first->objIdx = SNOW_MODEL_THIRD_GHOST;
        first->drawMode = SNOW_DRAW_G3_SEMI_TRANS;
        first->flags = 0;
        second = &g_SnowTmdQueue[g_SnowTmdQueueCount++];
        second->xformMode = SNOW_XFORM_KEEP;
        second->objIdx = g_SnowGhostBlinkModels[(g_SnowFrameCounter / 2) & 3];
        second->drawMode = SNOW_DRAW_G3_SEMI_TRANS;
        second->flags = 0;
    }
#endif
}
