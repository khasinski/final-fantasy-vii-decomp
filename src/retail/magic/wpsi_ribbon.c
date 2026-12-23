//! PSYQ=3.3 CC1=2.6.3
#include "wpsi.h"

// The points of a trail are a ring. The block of the macro counts for the choice of the registers.
#define WRAP_TRAIL_INDEX(index)                                                                                        \
    do {                                                                                                               \
        if ((index) < 0) {                                                                                             \
            (index) = TRAIL_LENGTH - 1;                                                                                \
        }                                                                                                              \
    } while (0)

// The ribbon that follows the thrown weapon. It winds around the path of the weapon,
// and its size changes from point to point.
void MagicDrawTrail(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    MagicTrailWork* work = TRAIL_WORK;
    MagicTrail* trail = &g_MagicTrails[effect->u.trail];
    MagicTrailStyle* style = &g_MagicTrailStyles[effect->u.trail];
    SVECTOR* points = g_MagicTrailPoints[effect->u.trail];
    SVECTOR* point;
    s32 length;
    s32 count;
    s32 angle;
    s32 index;
    s32 next;
    s32 step;

    if (!g_BattlePaused) {
        work->newest = g_MagicThrowPos;
        work->oldest = g_MagicThrowLastPos;
        work->middle.vx = (work->newest.vx + work->oldest.vx) >> 1;
        work->middle.vy = (work->newest.vy + work->oldest.vy) >> 1;
        work->middle.vz = (work->newest.vz + work->oldest.vz) >> 1;
        points[trail->write].vx = (work->middle.vx + work->oldest.vx) >> 1;
        points[trail->write].vy = (work->middle.vy + work->oldest.vy) >> 1;
        points[trail->write].vz = (work->middle.vz + work->oldest.vz) >> 1;
        MagicTrailPush(trail, &points[trail->write]);
        points[trail->write] = work->middle;
        MagicTrailPush(trail, &points[trail->write]);
        points[trail->write].vx = (work->middle.vx + work->newest.vx) >> 1;
        points[trail->write].vy = (work->middle.vy + work->newest.vy) >> 1;
        points[trail->write].vz = (work->middle.vz + work->newest.vz) >> 1;
        MagicTrailPush(trail, &points[trail->write]);
        points[trail->write] = work->newest;
        MagicTrailPush(trail, &points[trail->write]);
    }
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicForward, &g_MagicThrowDirection, &work->axis), &work->facing,
                         &work->axis);
    ApplyMatrixLV(&work->facing, &g_MagicForward, &work->direction);
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    SetFarColor(style->farColor.r, style->farColor.g, style->farColor.b);
    work->color = work->faded = *(s32*)&style->color;
    angle = effect->frame * style->spin + style->angle;
    work->height = style->height;
    work->width = style->width;
    index = trail->write - 1;
    count = trail->count - 1;
    length = style->length;
    if (index < 0) {
        index = TRAIL_LENGTH - 1;
    }
    work->edges[0] = *trail->points[index];
    work->edges[0].vx += (-length * work->direction.vx) >> 12;
    work->edges[0].vy += (-length * work->direction.vy) >> 12;
    work->edges[0].vz += (-length * work->direction.vz) >> 12;
    MagicProjectEdge(work, &work->edges[0], &work->edges[0]);
    for (step = 1; step <= count; step++) {
        WRAP_TRAIL_INDEX(index);
        next = index - 1;
        WRAP_TRAIL_INDEX(next);
        angle += style->twist;
        work->edges[0].vx = 0;
        work->edges[0].vy = work->height;
        work->edges[0].vz = length;
        work->angles.vz = angle - work->width;
        RotMatrixYXZ(&work->angles, &work->roll);
        ApplyMatrixSV(&work->roll, &work->edges[0], &work->edges[1]);
        ApplyMatrixSV(&work->facing, &work->edges[1], &work->edges[1]);
        work->angles.vz = angle + work->width;
        RotMatrixYXZ(&work->angles, &work->roll);
        ApplyMatrixSV(&work->roll, &work->edges[0], &work->edges[0]);
        ApplyMatrixSV(&work->facing, &work->edges[0], &work->edges[0]);
        work->height += style->heightStep;
        work->width += style->widthStep;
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
        MagicAddTrailSegment(work, count - step, count);
    }
    if (effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame >= 13) {
            trail->count -= 2;
        }
        if (trail->count < 2) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}
