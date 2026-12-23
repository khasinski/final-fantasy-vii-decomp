//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"

#define TUBE_SIDES 32
#define CREST_HEIGHT 180
#define RIBBON_WIDTH 300

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR turn; // vy: the angle about the middle, pad: its change in one frame
    s16 radius;
    s16 pad16;
    s16 rise;
    s16 pad1A;
    s16 index;
    s16 pad1E;
} HadesTrailEffect;

extern HadesTrailEffect g_BattleEffectSlots[];

// Goes round at the end of the buffer.
#define TRAIL_STEP(trail, read, next)                                                                                  \
    if (read >= trail->capacity) {                                                                                     \
        read = 0;                                                                                                      \
    }                                                                                                                  \
    next = read + 1;                                                                                                   \
    if (next >= trail->capacity) {                                                                                     \
        next = 0;                                                                                                      \
    }

// A tube along the way of something that flies up.
void MagicUpdateTubeTrail(void) {
    HadesTrailEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    HadesDrawCtx* ctx = SCRATCHPAD;
    HadesRingBuf* trail = &g_MagicRingBufs[slot->index];
    SVECTOR* points = g_MagicRingPoints[slot->index];
    s32 count;
    s32 read;
    s32 next;
    s32 step;
    s32 i;

    if (!g_BattlePaused) {
        points[trail->head] = slot->pos;
        MagicPushTrailPoint(trail, &points[trail->head]);
    }
    if (slot->frame == 0) {
        slot->frame++;
        return;
    }
    ctx->farColor = 0x400202;
    ctx->color = ctx->shaded = 0x787878;
    read = trail->tail;
    count = trail->count - 1;
    ctx->v[2] = *trail->entries[read];
    MagicBuildCircleVerts(ctx, &ctx->v[2], TUBE_SIDES, slot->radius);
    SetRotMatrix(&g_BattleWorldView);
    SetTransMatrix(&g_BattleWorldView);
    MagicProjectRingVerts(ctx, TUBE_SIDES);
    for (step = 1; step <= count; step++) {
        TRAIL_STEP(trail, read, next);
        ctx->prevOtz = ctx->otz;
        ctx->prevShaded = ctx->shaded;
        ctx->v[2] = *trail->entries[next];
        for (i = 0; i < TUBE_SIDES; i++) {
            g_MagicPrevCircleSxy[i] = g_MagicCircleSxy[i];
            g_MagicCircleVerts[i].vy = ctx->v[2].vy;
        }
        MagicProjectRingVerts(ctx, TUBE_SIDES);
        MagicAddTubeSegment(ctx, step, count, TUBE_SIDES);
        read++;
    }
    if (slot->frame >= 40) {
        slot->state = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        slot->pos.vy += slot->rise;
        slot->frame++;
    }
}

// A ribbon with a crest on its outer side, around the middle.
void MagicUpdateCrestTrail(void) {
    HadesTrailEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    HadesDrawCtx* ctx = SCRATCHPAD;
    HadesRingBuf* trail = &g_MagicRingBufs[slot->index];
    HadesRingBuf* crest = &g_MagicRingBufs[slot->index + 1];
    SVECTOR* points = g_MagicRingPoints[slot->index];
    s32 count;
    s32 read;
    s32 next;
    s32 step;

    ctx->rot.vx = 0;
    ctx->rot.vy = slot->turn.vy;
    ctx->rot.vz = 0;
    RotMatrix(&ctx->rot, &ctx->mat);
    if (!g_BattlePaused) {
        ctx->v[0].vx = 0;
        ctx->v[0].vy = 0;
        ctx->v[0].vz = -slot->radius;
        ApplyMatrixSV(&ctx->mat, &ctx->v[0], &ctx->v[0]);
        points[trail->head].vx = slot->pos.vx + ctx->v[0].vx;
        points[trail->head].vy = slot->pos.vy + ctx->v[0].vy;
        points[trail->head].vz = slot->pos.vz + ctx->v[0].vz;
        MagicPushTrailPoint(trail, &points[trail->head]);
        ctx->v[0].vx = 0;
        ctx->v[0].vy = 0;
        ctx->v[0].vz = -slot->radius - 100;
        ApplyMatrixSV(&ctx->mat, &ctx->v[0], &ctx->v[0]);
        points[trail->head].vx = slot->pos.vx + ctx->v[0].vx;
        points[trail->head].vy = slot->pos.vy + ctx->v[0].vy;
        points[trail->head].vz = slot->pos.vz + ctx->v[0].vz;
        MagicPushTrailPoint(crest, &points[crest->head]);
    }
    if (slot->frame == 0) {
        slot->frame++;
        return;
    }
    SetRotMatrix(&g_BattleWorldView);
    SetTransMatrix(&g_BattleWorldView);
    ctx->farColor = 0x301818;
    ctx->color = ctx->shaded = 0x100202;
    ctx->farColor2 = 0x787878;
    ctx->color2 = ctx->shaded2 = 0x480202;
    read = trail->tail;
    count = trail->count - 1;
    ctx->v[2] = *trail->entries[read];
    ctx->edge[0].vx = ctx->v[2].vx;
    ctx->edge[0].vy = ctx->v[2].vy - CREST_HEIGHT;
    ctx->edge[0].vz = ctx->v[2].vz;
    ctx->edge[1].vx = ctx->v[2].vx;
    ctx->edge[1].vy = ctx->v[2].vy + CREST_HEIGHT;
    ctx->edge[1].vz = ctx->v[2].vz;
    ctx->edge[2] = *crest->entries[read];
    MagicProjectTri(ctx, &ctx->edge[0], &ctx->edge[1], &ctx->edge[2]);
    for (step = 1; step <= count; step++) {
        TRAIL_STEP(trail, read, next);
        ctx->prevSxy[0] = ctx->sxy[0];
        ctx->prevSxy[1] = ctx->sxy[1];
        ctx->prevSxy[2] = ctx->sxy[2];
        ctx->prevOtz = ctx->otz;
        ctx->prevShaded = ctx->shaded;
        ctx->prevShaded2 = ctx->shaded2;
        ctx->v[2] = *trail->entries[next];
        ctx->edge[0].vx = ctx->v[2].vx;
        ctx->edge[0].vy = ctx->v[2].vy - CREST_HEIGHT;
        ctx->edge[0].vz = ctx->v[2].vz;
        ctx->edge[1].vx = ctx->v[2].vx;
        ctx->edge[1].vy = ctx->v[2].vy + CREST_HEIGHT;
        ctx->edge[1].vz = ctx->v[2].vz;
        ctx->edge[2] = *crest->entries[next];
        MagicProjectTri(ctx, &ctx->edge[0], &ctx->edge[1], &ctx->edge[2]);
        MagicAddCrestSegment(ctx, step, count);
        read++;
    }
    if (slot->frame >= 40) {
        slot->state = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        slot->turn.vy += slot->turn.pad;
        slot->frame++;
    }
}

// A flat ribbon that rises from the ground.
void MagicUpdateRibbonTrail(void) {
    HadesTrailEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    HadesDrawCtx* ctx = SCRATCHPAD;
    HadesRingBuf* trail = &g_MagicRingBufs[slot->index];
    SVECTOR* points = g_MagicRingPoints[slot->index];
    s32 count;
    s32 read;
    s32 next;
    s32 step;

    ctx->rot.vx = 0;
    ctx->rot.vy = slot->turn.vy;
    ctx->rot.vz = 0;
    RotMatrix(&ctx->rot, &ctx->mat);
    if (!g_BattlePaused) {
        ctx->v[0].vx = 0;
        ctx->v[0].vy = 0;
        ctx->v[0].vz = -slot->radius;
        ApplyMatrixSV(&ctx->mat, &ctx->v[0], &ctx->v[0]);
        points[trail->head].vx = slot->pos.vx + ctx->v[0].vx;
        points[trail->head].vy = slot->pos.vy + ctx->v[0].vy;
        points[trail->head].vz = slot->pos.vz + ctx->v[0].vz;
        MagicPushTrailPoint(trail, &points[trail->head]);
    }
    if (slot->frame == 0) {
        slot->frame++;
        return;
    }
    ctx->v[0].vx = -RIBBON_WIDTH;
    ctx->v[0].vy = 0;
    ctx->v[0].vz = 0;
    ctx->v[1].vx = RIBBON_WIDTH;
    ctx->v[1].vy = 0;
    ctx->v[1].vz = 0;
    ApplyMatrixSV(&ctx->mat, &ctx->v[0], &ctx->v[0]);
    ApplyMatrixSV(&ctx->mat, &ctx->v[1], &ctx->v[1]);
    SetRotMatrix(&g_BattleWorldView);
    SetTransMatrix(&g_BattleWorldView);
    ctx->farColor = 0x400202;
    ctx->color = ctx->shaded = 0x787878;
    read = trail->tail;
    count = trail->count - 1;
    ctx->v[2] = *trail->entries[read];
    ctx->edge[0].vx = ctx->v[2].vx + ctx->v[0].vx;
    ctx->edge[0].vy = ctx->v[2].vy + ctx->v[0].vy;
    ctx->edge[0].vz = ctx->v[2].vz + ctx->v[0].vz;
    ctx->edge[1].vx = ctx->v[2].vx + ctx->v[1].vx;
    ctx->edge[1].vy = ctx->v[2].vy + ctx->v[1].vy;
    ctx->edge[1].vz = ctx->v[2].vz + ctx->v[1].vz;
    MagicProjectTri(ctx, &ctx->edge[0], &ctx->edge[1], &ctx->edge[0]);
    for (step = 1; step <= count; step++) {
        TRAIL_STEP(trail, read, next);
        ctx->prevSxy[0] = ctx->sxy[0];
        ctx->prevSxy[1] = ctx->sxy[1];
        ctx->prevOtz = ctx->otz;
        ctx->prevShaded = ctx->shaded;
        ctx->v[2] = *trail->entries[next];
        ctx->edge[0].vx = ctx->v[2].vx + ctx->v[0].vx;
        ctx->edge[0].vy = ctx->v[2].vy + ctx->v[0].vy;
        ctx->edge[0].vz = ctx->v[2].vz + ctx->v[0].vz;
        ctx->edge[1].vx = ctx->v[2].vx + ctx->v[1].vx;
        ctx->edge[1].vy = ctx->v[2].vy + ctx->v[1].vy;
        ctx->edge[1].vz = ctx->v[2].vz + ctx->v[1].vz;
        MagicProjectTri(ctx, &ctx->edge[0], &ctx->edge[1], &ctx->edge[0]);
        MagicAddRibbonSegment(ctx, step, count);
        read++;
    }
    if (slot->frame >= 40) {
        slot->state = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        slot->pos.vy += slot->rise;
        slot->frame++;
    }
}
