//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include "../snobo/run_time.h"
#include "../snobo/snow.h"
#include "../snobo/yaw.h"

// The first release has longer recordings and keeps no times with them.
#ifdef RETAIL_JP
#define SNOW_GHOST_FRAMES 8736
#define SNOW_GHOST_BYTES 0x20000
#define SNOW_GHOST_SHOWN() (g_SnowGhostStyle < 2)
#define SNOW_GHOST_MODEL(style) (style)
#else
#define SNOW_GHOST_FRAMES 7088
#define SNOW_GHOST_BYTES 0x1A000
#define SNOW_GHOST_SHOWN() (g_SnowGhostStyle)
#define SNOW_GHOST_MODEL(style) ((style) - 1)
#endif

// One frame of a recorded run, with the high byte of every number first.
typedef struct {
    u8 x[3];
    u8 y[3];
    u8 z[3];
    u8 pitch[2];
    u8 heading[2];
    u8 roll[2];
} SnowGhostFrame;

// The first recording is the run in progress, the others the best run of every course.
typedef struct {
    /* 0x00 */ s16 valid;
    /* 0x02 */ s16 frame;
    /* 0x04 */ s16 frameCount;
    /* 0x06 */ s16 pad06;
    /* 0x08 */ SnowGhostFrame* frames;
#ifndef RETAIL_JP
    /* 0x0C */ SnowTime time;
#endif
} SnowGhost;

typedef struct {
    /* 0x00 */ MATRIX mat;
    /* 0x20 */ s16 xformMode;
    /* 0x22 */ s16 objIdx;
    /* 0x24 */ u32 drawMode;
    /* 0x28 */ u32 flags;
} SnowTmdQueueItem;

typedef struct {
    /* 0x00 */ u8 pad00[0x10];
    /* 0x10 */ SVECTOR tilt;
    /* 0x18 */ u8 pad18[0x28];
    /* 0x40 */ MATRIX mat;
    /* 0x60 */ MATRIX yaw;
} SnowGhostWork;

#define SNOW_GHOST_WORK ((SnowGhostWork*)0x1F800000)

extern SnowGhost g_SnowGhosts[];
extern s16 g_SnowGhostStyle; // or whether to show the ghost at all
extern s16 g_SnowGhostModels[2][2];
extern s16 g_SnowGhostBlinkModels[];
extern s16 g_Snow2CourseIdx;
extern s16 g_Snow2FrameMode;
extern u16 g_SnowFrameCounter;
extern MATRIX g_SnowCamMat;
extern SnowPoint g_SnowCamPos;
extern SnowTmdQueueItem g_SnoboTmdQueue[];
extern s16 g_SnoboTmdQueueCount;

static inline void SnowCopyWords(s32* dst, s32* src, s32 count) {
    while (--count != -1) {
        *dst++ = *src++;
    }
}

// Keeps the run that has just ended as the best one.
void Snow2SaveGhost(void) {
    SnowGhost* ghost = &g_SnowGhosts[g_Snow2CourseIdx];

    ghost->valid = 1;
    ghost->frameCount = g_SnowGhosts[0].frame;
#ifndef RETAIL_JP
    ghost->time = g_SnowRunTime;
#endif
    SnowCopyWords((s32*)ghost->frames, (s32*)g_SnowGhosts[0].frames, SNOW_GHOST_BYTES / 4);
}

void Snow2RecordGhostFrame(void) {
    SnowGhostFrame* frame;
    s32 value;

    if (g_Snow2CourseIdx && g_Snow2FrameMode && (value = g_SnowGhosts[0].frame) < SNOW_GHOST_FRAMES) {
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
    SnowTmdQueueItem* rider = &g_SnoboTmdQueue[g_SnoboTmdQueueCount++];
    SnowTmdQueueItem* board;

    rider->mat = *mat;
    rider->xformMode = 0;
    rider->objIdx = g_SnowGhostModels[kind][0];
    rider->drawMode = 3;
    rider->flags = 0;
    board = &g_SnoboTmdQueue[g_SnoboTmdQueueCount++];
    board->xformMode = 2; // where the last one was
    board->objIdx = g_SnowGhostModels[kind][1];
    board->drawMode = 3;
    board->flags = 0;
}

// Draws the rider of the best run where he was at this moment.
void Snow2UpdateGhost(void) {
    SnowGhostWork* work;
    SVECTOR unused; // only takes room on the stack
    SnowGhost* ghost;
    SnowGhostFrame* data;
    s32 style;
    s32 value; // the frame, then a coordinate

    if (!g_Snow2CourseIdx) {
        return;
    }
    ghost = &g_SnowGhosts[g_Snow2CourseIdx];
    if (!ghost->valid) {
        return;
    }
    work = SNOW_GHOST_WORK;
    value = ghost->frame;
    if (g_Snow2FrameMode && value + 1 < ghost->frameCount) {
        ghost->frame = ++value;
    }
    if (value < 0 || !SNOW_GHOST_SHOWN()) {
        return;
    }
    data = &ghost->frames[value];
    work->tilt.vx = (data->pitch[0] << 8) | data->pitch[1];
    work->tilt.vy = 0;
    work->tilt.vz = (data->roll[0] << 8) | data->roll[1];
    RotMatrixYXZ(&work->tilt, &work->mat);
    SnowYawMatrixAt(&g_SnowSinCos[((data->heading[0] << 8) | data->heading[1]) & 0xFFF], &work->yaw);
    MulMatrix0(&work->mat, &work->yaw, &work->mat);
    value = (data->x[0] << 24) | (data->x[1] << 16) | (data->x[2] << 8);
    work->mat.t[0] = (value >> 12) - g_SnowCamPos.x;
    value = (data->y[0] << 24) | (data->y[1] << 16) | (data->y[2] << 8);
    work->mat.t[1] = (value >> 12) - g_SnowCamPos.y;
    value = (data->z[0] << 24) | (data->z[1] << 16) | (data->z[2] << 8);
    work->mat.t[2] = (value >> 12) - g_SnowCamPos.z;
    CompMatrix(&g_SnowCamMat, &work->mat, &work->mat);
#ifdef RETAIL_JP
    SnowQueueGhost(&work->mat, g_SnowGhostStyle);
#else
    style = g_SnowGhostStyle;
    if (style < 3) {
        SnowQueueGhost(&work->mat, style - 1);
    } else {
        SnowTmdQueueItem* rider = &g_SnoboTmdQueue[g_SnoboTmdQueueCount++];
        SnowTmdQueueItem* board;

        rider->mat = work->mat;
        rider->xformMode = 0;
        rider->objIdx = 280;
        rider->drawMode = 3;
        rider->flags = 0;
        board = &g_SnoboTmdQueue[g_SnoboTmdQueueCount++];
        board->xformMode = 2; // where the last one was
        board->objIdx = g_SnowGhostBlinkModels[(g_SnowFrameCounter / 2) & 3];
        board->drawMode = 3;
        board->flags = 0;
    }
#endif
}
