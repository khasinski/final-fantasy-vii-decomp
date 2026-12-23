//! PSYQ=3.3 CC1=2.6.3
#include "sldfang_slash.h"

#define HAND_BONE 10
#define CLAW_HEIGHT -380
#define CLAW_WORK ((MagicClawWork*)0x1F800000)

typedef struct {
    s32 width; // an angle
    s32 radius;
} MagicClawEdge;

// In the scratchpad.
typedef struct {
    s32 pad0;
    long depthCue;
    s32 depth;
    long flag;
    SVECTOR newest;
    SVECTOR oldest;
    SVECTOR middle;
    u8 pad28[8];
    SVECTOR edges[2];
    s32 points[2]; // SXY
    u8 pad48[0x48];
    s32 lastPoints[2];
    u8 pad98[0x48];
    s32 lastDepth;
    s32 color;
    s32 faded;
    s32 lastFaded;
    u8 padF0[0x10];
    SVECTOR angles;
    MATRIX turn;
    VECTOR direction;
} MagicClawWork;

extern VECTOR g_MagicForward;
extern MagicClawEdge g_MagicClawShape[TRAIL_LENGTH]; // from 1
extern MagicClawEdge g_MagicShortClawShape[TRAIL_LENGTH];

void MagicProjectEdge(MagicClawWork* work, SVECTOR* left, SVECTOR* right);
void MagicAddTrailSegment(MagicClawWork* work, s32 step, s32 count);

// Not matching: the original has index and points in each other's register.
// The trail follows the hand of the target, and the claw winds around the trail.
void MagicDrawClaw(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;
    MagicClawWork* work = CLAW_WORK;
    MagicTrail* trail = &g_MagicTrails[effect->trail];
    SVECTOR* points = g_MagicTrailPoints[effect->trail];
    SVECTOR* point;
    s32 radius;
    s32 reach;
    s32 angle;
    s32 twist;
    s32 index;
    s32 next;
    s32 count;
    s32 i;
    s32 yaw;

    if (!g_BattlePaused) {
        BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[HAND_BONE], &work->newest);
        work->newest.vy = CLAW_HEIGHT;
        index = trail->write - 1;
        if (index < 0) {
            index = TRAIL_LENGTH - 1;
        }
        work->oldest = points[index];
        if (effect->frame < 10) {
            points[trail->write].vx = (work->newest.vx + work->oldest.vx) >> 1;
            points[trail->write].vy = CLAW_HEIGHT;
            points[trail->write].vz = (work->newest.vz + work->oldest.vz) >> 1;
        } else {
            work->middle.vx = (work->newest.vx + work->oldest.vx) >> 1;
            work->middle.vy = CLAW_HEIGHT;
            work->middle.vz = (work->newest.vz + work->oldest.vz) >> 1;
            points[trail->write].vx = (work->middle.vx + work->oldest.vx) >> 1;
            points[trail->write].vy = CLAW_HEIGHT;
            points[trail->write].vz = (work->middle.vz + work->oldest.vz) >> 1;
            MagicTrailPush(trail, &points[trail->write]);
            points[trail->write] = work->middle;
            MagicTrailPush(trail, &points[trail->write]);
            points[trail->write].vx = (work->middle.vx + work->newest.vx) >> 1;
            points[trail->write].vy = CLAW_HEIGHT;
            points[trail->write].vz = (work->middle.vz + work->newest.vz) >> 1;
        }
        MagicTrailPush(trail, &points[trail->write]);
        points[trail->write] = work->newest;
        MagicTrailPush(trail, &points[trail->write]);
    }
    angle = effect->angle + effect->frame * g_MagicSlashLooks[0].turn;
    twist = g_MagicSlashLooks[0].step;
    yaw = g_BattleModels[g_MagicTarget].rootRot.vy;
    work->angles.vx = 0;
    work->angles.vy = yaw;
    work->angles.vz = 0;
    RotMatrixYXZ(&work->angles, &work->turn);
    ApplyMatrixLV(&work->turn, &g_MagicForward, &work->direction);
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    SetFarColor(g_MagicSlashLooks[0].far.r, g_MagicSlashLooks[0].far.g, g_MagicSlashLooks[0].far.b);
    work->color = work->faded = *(s32*)&g_MagicSlashLooks[0].color;
    count = trail->count - 1;
    radius = effect->radius;
    reach = effect->reach;
    index = trail->write - 1;
    if (index < 0) {
        index = TRAIL_LENGTH - 1;
    }
    work->edges[0] = *trail->points[index];
    work->edges[0].vx += reach * work->direction.vx >> 12;
    work->edges[0].vy += reach * work->direction.vy >> 12;
    work->edges[0].vz += reach * work->direction.vz >> 12;
    MagicProjectEdge(work, &work->edges[0], &work->edges[0]);
    for (i = 1; i <= count; i++) {
        if (index < 0) {
            index = TRAIL_LENGTH - 1;
        }
        next = index - 1;
        if (next < 0) {
            next = TRAIL_LENGTH - 1;
        }
        angle += twist;
        work->edges[0].vx = 0;
        work->edges[0].vy = -(g_MagicClawShape[i].radius + radius);
        work->edges[0].vz = reach;
        work->angles.vz = angle - g_MagicClawShape[i].width;
        RotMatrixYXZ(&work->angles, &work->turn);
        ApplyMatrixSV(&work->turn, &work->edges[0], &work->edges[1]);
        work->angles.vz = angle + g_MagicClawShape[i].width;
        RotMatrixYXZ(&work->angles, &work->turn);
        ApplyMatrixSV(&work->turn, &work->edges[0], &work->edges[0]);
        point = trail->points[next];
        index--;
        work->edges[0].vx += point->vx;
        work->edges[0].vy += point->vy;
        work->edges[0].vz += point->vz;
        work->edges[1].vx += point->vx;
        work->edges[1].vy += point->vy;
        work->edges[1].vz += point->vz;
        work->lastPoints[0] = work->points[0];
        work->lastPoints[1] = work->points[1];
        work->lastDepth = work->depth;
        work->lastFaded = work->faded;
        SetRotMatrix(&g_BattleWorldView.m);
        SetTransMatrix(&g_BattleWorldView.m);
        MagicProjectEdge(work, &work->edges[0], &work->edges[1]);
        MagicAddTrailSegment(work, count - i, count);
    }
    if (effect->frame >= 24) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame >= 16) {
            trail->count -= 2;
        }
        effect->frame++;
    }
}

// The second set is shorter and lasts less.
void MagicDrawShortClaw(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;
    MagicClawWork* work = CLAW_WORK;
    MagicTrail* trail = &g_MagicTrails[effect->trail];
    SVECTOR* points = g_MagicTrailPoints[effect->trail];
    SVECTOR* point;
    s32 radius;
    s32 reach;
    s32 angle;
    s32 twist;
    s32 index;
    s32 next;
    s32 count;
    s32 i;
    s32 yaw;

    if (!g_BattlePaused) {
        BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[HAND_BONE], &work->newest);
        work->newest.vy = CLAW_HEIGHT;
        index = trail->write - 1;
        if (index < 0) {
            index = TRAIL_LENGTH - 1;
        }
        work->oldest = points[index];
        if (effect->frame < 2) {
            points[trail->write].vx = (work->newest.vx + work->oldest.vx) >> 1;
            points[trail->write].vy = CLAW_HEIGHT;
            points[trail->write].vz = (work->newest.vz + work->oldest.vz) >> 1;
        } else {
            work->middle.vx = (work->newest.vx + work->oldest.vx) >> 1;
            work->middle.vy = CLAW_HEIGHT;
            work->middle.vz = (work->newest.vz + work->oldest.vz) >> 1;
            points[trail->write].vx = (work->middle.vx + work->oldest.vx) >> 1;
            points[trail->write].vy = CLAW_HEIGHT;
            points[trail->write].vz = (work->middle.vz + work->oldest.vz) >> 1;
            MagicTrailPush(trail, &points[trail->write]);
            points[trail->write] = work->middle;
            MagicTrailPush(trail, &points[trail->write]);
            points[trail->write].vx = (work->middle.vx + work->newest.vx) >> 1;
            points[trail->write].vy = CLAW_HEIGHT;
            points[trail->write].vz = (work->middle.vz + work->newest.vz) >> 1;
        }
        MagicTrailPush(trail, &points[trail->write]);
        points[trail->write] = work->newest;
        MagicTrailPush(trail, &points[trail->write]);
    }
    angle = effect->angle + effect->frame * g_MagicSlashLooks[1].turn;
    twist = g_MagicSlashLooks[1].step;
    yaw = g_BattleModels[g_MagicTarget].rootRot.vy;
    work->angles.vx = 0;
    work->angles.vy = yaw;
    work->angles.vz = 0;
    RotMatrixYXZ(&work->angles, &work->turn);
    ApplyMatrixLV(&work->turn, &g_MagicForward, &work->direction);
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    SetFarColor(g_MagicSlashLooks[1].far.r, g_MagicSlashLooks[1].far.g, g_MagicSlashLooks[1].far.b);
    work->color = work->faded = *(s32*)&g_MagicSlashLooks[1].color;
    count = trail->count - 1;
    radius = effect->radius;
    reach = effect->reach;
    if (count > 15) {
        count = 15;
    }
    index = trail->write - 1;
    if (index < 0) {
        index = TRAIL_LENGTH - 1;
    }
    work->edges[0] = *trail->points[index];
    work->edges[0].vx += reach * work->direction.vx >> 12;
    work->edges[0].vy += reach * work->direction.vy >> 12;
    work->edges[0].vz += reach * work->direction.vz >> 12;
    MagicProjectEdge(work, &work->edges[0], &work->edges[0]);
    for (i = 1; i <= count; i++) {
        if (index < 0) {
            index = TRAIL_LENGTH - 1;
        }
        next = index - 1;
        if (next < 0) {
            next = TRAIL_LENGTH - 1;
        }
        angle += twist;
        work->edges[0].vx = 0;
        work->edges[0].vy = -(g_MagicShortClawShape[i].radius + radius);
        work->edges[0].vz = reach;
        work->angles.vz = angle - g_MagicShortClawShape[i].width;
        RotMatrixYXZ(&work->angles, &work->turn);
        ApplyMatrixSV(&work->turn, &work->edges[0], &work->edges[1]);
        work->angles.vz = angle + g_MagicShortClawShape[i].width;
        RotMatrixYXZ(&work->angles, &work->turn);
        ApplyMatrixSV(&work->turn, &work->edges[0], &work->edges[0]);
        point = trail->points[next];
        index--;
        work->edges[0].vx += point->vx;
        work->edges[0].vy += point->vy;
        work->edges[0].vz += point->vz;
        work->edges[1].vx += point->vx;
        work->edges[1].vy += point->vy;
        work->edges[1].vz += point->vz;
        work->lastPoints[0] = work->points[0];
        work->lastPoints[1] = work->points[1];
        work->lastDepth = work->depth;
        work->lastFaded = work->faded;
        SetRotMatrix(&g_BattleWorldView.m);
        SetTransMatrix(&g_BattleWorldView.m);
        MagicProjectEdge(work, &work->edges[0], &work->edges[1]);
        MagicAddTrailSegment(work, count - i, count);
    }
    if (effect->frame >= 16) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame >= 7) {
            trail->count -= 2;
        }
        effect->frame++;
    }
}
