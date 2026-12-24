// The body of the two claws of sldfang_claw.c, which defines what differs between them:
// CLAW_FUNCTION, CLAW_LOOK (of g_MagicSlashLooks), CLAW_SHAPE, CLAW_LONGEST (the points of the trail, when not all),
// CLAW_SLOW_FRAMES (so long the trail gets one point between two places of the hand, then three), CLAW_FADE_START
// (from here on the trail gets shorter) and CLAW_FRAMES.
void CLAW_FUNCTION(void) {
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
        BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[HAND_BONE], &work->newest);
        work->newest.vy = CLAW_HEIGHT;
        index = trail->write - 1;
        if (index < 0) {
            index = TRAIL_LENGTH - 1;
        }
        work->oldest = points[index];
        if (effect->frame < CLAW_SLOW_FRAMES) {
            points[trail->write].vx = (work->newest.vx + work->oldest.vx) >> 1;
            points[trail->write].vy = CLAW_HEIGHT;
            points[trail->write].vz = (work->newest.vz + work->oldest.vz) >> 1;
            MagicTrailPush(trail, &points[trail->write]);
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
            MagicTrailPush(trail, &points[trail->write]);
        }
        points[trail->write] = work->newest;
        MagicTrailPush(trail, &points[trail->write]);
    }
    angle = effect->angle + effect->frame * g_MagicSlashLooks[CLAW_LOOK].turn;
    twist = g_MagicSlashLooks[CLAW_LOOK].step;
    yaw = g_BattleModels[g_MagicCaster].rootRot.vy;
    work->angles.vx = 0;
    work->angles.vy = yaw;
    work->angles.vz = 0;
    RotMatrixYXZ(&work->angles, &work->turn);
    ApplyMatrixLV(&work->turn, &g_MagicClawForward, &work->direction);
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    SetFarColor(g_MagicSlashLooks[CLAW_LOOK].far.r, g_MagicSlashLooks[CLAW_LOOK].far.g,
        g_MagicSlashLooks[CLAW_LOOK].far.b);
    work->color = work->faded = *(s32*)&g_MagicSlashLooks[CLAW_LOOK].color;
    count = trail->count - 1;
    radius = effect->radius;
    reach = effect->reach;
#ifdef CLAW_LONGEST
    if (count > CLAW_LONGEST - 1) {
        count = CLAW_LONGEST - 1;
    }
#endif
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
        work->edges[0].vy = -(CLAW_SHAPE[i].radius + radius);
        work->edges[0].vz = reach;
        work->angles.vz = angle - CLAW_SHAPE[i].width;
        RotMatrixYXZ(&work->angles, &work->turn);
        ApplyMatrixSV(&work->turn, &work->edges[0], &work->edges[1]);
        work->angles.vz = angle + CLAW_SHAPE[i].width;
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
    if (effect->frame >= CLAW_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame >= CLAW_FADE_START) {
            trail->count -= 2;
        }
        effect->frame++;
    }
}
