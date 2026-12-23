//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 pad0C;
    s16 angle;
    s16 pad10[2];
    s16 width;
    s16 widthStep;
    s16 distance;
    s16 rise;
    s16 index;
    s16 lifetime; // the spawner counts the ribbons per frame here
} HadesRibbonEffect;

extern HadesRibbonEffect g_BattleEffectSlots[];
extern s32 g_MagicRibbonColor;
extern s32 g_MagicRibbonFarColor;
extern s32 g_MagicRibbonCount;
extern CVECTOR g_MagicRingBaseColor;
extern CVECTOR g_MagicRingFadeColor;
extern CVECTOR g_MagicRingColor;
extern CVECTOR g_MagicRingFarColor;

// Projects the two edges of a ribbon at one of its points.
#define PROJECT_RIBBON_POINT(ctx, point)                                                                               \
    (ctx)->v[2] = *(point);                                                                                            \
    (ctx)->edge[0].vx = (ctx)->v[2].vx + (ctx)->v[0].vx;                                                               \
    (ctx)->edge[0].vy = (ctx)->v[2].vy + (ctx)->v[0].vy;                                                               \
    (ctx)->edge[0].vz = (ctx)->v[2].vz + (ctx)->v[0].vz;                                                               \
    (ctx)->edge[1].vx = (ctx)->v[2].vx + (ctx)->v[1].vx;                                                               \
    (ctx)->edge[1].vy = (ctx)->v[2].vy + (ctx)->v[1].vy;                                                               \
    (ctx)->edge[1].vz = (ctx)->v[2].vz + (ctx)->v[1].vz;                                                               \
    MagicProjectTri(ctx, &(ctx)->edge[0], &(ctx)->edge[1], &(ctx)->edge[0])

// A ribbon of light that rises out of the fog, wide in the middle of its life.
void MagicUpdateRibbon(void) {
    HadesRibbonEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    HadesDrawCtx* ctx = SCRATCHPAD;
    HadesRingBuf* ring = &g_MagicRingBufs[slot->index];
    SVECTOR* points = g_MagicRingPoints[slot->index];
    s32 count;
    s32 i;
    s32 step;
    s32 next;

    ctx->rot.vx = 0;
    ctx->rot.vy = slot->angle;
    ctx->rot.vz = 0;
    RotMatrix(&ctx->rot, &ctx->mat);
    if (slot->frame == 0) {
        ctx->v[0].vx = 0;
        ctx->v[0].vy = 0;
        ctx->v[0].vz = -slot->distance;
        ApplyMatrixSV(&ctx->mat, &ctx->v[0], &ctx->v[0]);
        ctx->v[0].vx += slot->pos.vx;
        ctx->v[0].vy += slot->pos.vy;
        ctx->v[0].vz += slot->pos.vz;
        for (i = 0; i < ring->capacity - 1; i++) {
            points[ring->head].vx = ctx->v[0].vx;
            points[ring->head].vy = ctx->v[0].vy;
            points[ring->head].vz = ctx->v[0].vz;
            MagicPushTrailPoint(ring, &points[ring->head]);
            ctx->v[0].vy += slot->rise;
        }
    }

    ctx->v[0].vx = -(slot->width >> 1);
    ctx->v[0].vy = 0;
    ctx->v[0].vz = 0;
    ctx->v[1].vx = slot->width >> 1;
    ctx->v[1].vy = 0;
    ctx->v[1].vz = 0;
    ApplyMatrixSV(&ctx->mat, &ctx->v[0], &ctx->v[0]);
    ApplyMatrixSV(&ctx->mat, &ctx->v[1], &ctx->v[1]);
    SetRotMatrix(&g_MagicWorldMat);
    SetTransMatrix(&g_MagicFogWorldMat);
    ctx->farColor = g_MagicRibbonFarColor;
    ctx->color = ctx->shaded = g_MagicRibbonColor;
    i = ring->tail;
    count = ring->count - 1;
    PROJECT_RIBBON_POINT(ctx, ring->entries[i]);
    for (step = 1; step <= count; step++) {
        if (i >= ring->capacity) {
            i = 0;
        }
        next = i + 1;
        if (next >= ring->capacity) {
            next = 0;
        }
        ctx->prevSxy[0] = ctx->sxy[0];
        ctx->prevSxy[1] = ctx->sxy[1];
        ctx->prevOtz = ctx->otz;
        ctx->prevShaded = ctx->shaded;
        PROJECT_RIBBON_POINT(ctx, ring->entries[next]);
        MagicAddRibbonSegment(ctx, step, count);
        i++;
    }

    if (slot->frame >= slot->lifetime - 1) {
        slot->state = EFFECT_DONE;
        g_MagicRibbonCount--;
    }
    if (!g_BattlePaused) {
        if (slot->frame < slot->lifetime / 2) {
            slot->width += slot->widthStep;
        } else {
            slot->width -= slot->widthStep;
        }
        slot->frame++;
    }
}

void MagicSpawnRibbons(void) {
    HadesRibbonEffect* slot;
    HadesRibbonEffect* child;
    s32 count;
    s32 i;
    s32 value;

    if (!g_BattlePaused) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        if (slot->frame == 0) {
            slot->lifetime = 1;
        }
        if (slot->frame >= 2 && slot->frame < 19) {
            count = slot->lifetime;
            if ((s16)(slot->frame % 3) == 0) {
                slot->lifetime++;
            }
            if (count > 5) {
                count = 5;
            }
            for (i = 0; i < count; i++) {
                if (g_MagicRibbonCount >= HADES_RIBBON_COUNT - 1) {
                    break;
                }
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRibbon)];
                child->pos.vx = child->pos.vz = 0;
                child->pos.vy = 0;
                child->angle = rand() % 2048 + g_MagicRibbonCount * 300;
                value = rand() % 370 + 130 + slot->frame;
                child->width = child->widthStep = value / 2;
                child->distance = rand() % 1250 + 1550;
                child->rise = -(rand() % 250 + 250);
                child->index = g_MagicRibbonCount;
                value = rand();
                child->lifetime = value % 4 + 4;
                g_MagicRingBufs[g_MagicRibbonCount].head = g_MagicRingBufs[g_MagicRibbonCount].tail =
                    g_MagicRingBufs[g_MagicRibbonCount].count = 0;
                g_MagicRingBufs[g_MagicRibbonCount].capacity = 14;
                g_MagicRibbonCount++;
            }
        }
        if (slot->frame >= 18) {
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}

// The ring of light that goes up around Hades. It turns white and then fades.
void MagicUpdateLightRing(void) {
    HadesRibbonEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    HadesDrawCtx* ctx = SCRATCHPAD;
    HadesRingBuf* ring = &g_MagicRingBufs[slot->index];
    SVECTOR* points = g_MagicRingPoints[slot->index];
    s32 count;
    s32 i;
    s32 j;
    s32 cur;
    s32 next;
    s32 frame;
    s32 fade;

    if (!g_BattlePaused && (slot->frame == 0 || (slot->frame >= 2 && slot->frame < 5))) {
        points[ring->head] = slot->pos;
        MagicPushTrailPoint(ring, &points[ring->head]);
    }
    if (slot->frame == 0) {
        slot->frame++;
        return;
    }

    ctx->farColor = *(s32*)&g_MagicRingFarColor;
    ctx->color = ctx->shaded = *(s32*)&g_MagicRingColor;
    cur = ring->tail;
    count = ring->count - 1;
    ctx->v[2] = *ring->entries[cur];
    MagicBuildCircleVerts(ctx, &ctx->v[2], 32, 3000);
    SetRotMatrix(&g_MagicWorldMat);
    SetTransMatrix(&g_MagicFogWorldMat);
    MagicProjectRingVerts(ctx, 32);
    for (i = 1; i <= count; i++) {
        if (cur >= ring->capacity) {
            cur = 0;
        }
        next = cur + 1;
        if (next >= ring->capacity) {
            next = 0;
        }
        ctx->prevOtz = ctx->otz;
        ctx->prevShaded = ctx->shaded;
        ctx->v[2] = *ring->entries[next];
        for (j = 0; j < 32; j++) {
            g_MagicPrevCircleSxy[j] = g_MagicCircleSxy[j];
            g_MagicCircleVerts[j].vy = ctx->v[2].vy;
        }
        MagicProjectRingVerts(ctx, 32);
        MagicAddTubeSegment(ctx, i, count, 32);
        cur++;
    }

    if (!g_BattlePaused) {
        frame = slot->frame;
        if (frame >= 2) {
            frame -= 2;
            if (frame < 3) {
                slot->pos.vy += slot->rise;
            } else {
                frame -= 3;
                if (frame < 8) {
                    fade = (frame + 1) << 9;
                    if (fade > 0x1000) {
                        fade = 0x1000;
                    }
                    SetFarColor(g_MagicRingBaseColor.r, g_MagicRingBaseColor.g, g_MagicRingBaseColor.b);
                    DpqColor(&g_MagicRingFadeColor, fade, &g_MagicRingFarColor);
                } else {
                    frame -= 8;
                    if (frame < 6) {
                        g_MagicRingFadeColor = g_MagicRingBaseColor;
                    } else {
                        frame -= 6;
                        if (frame < 10) {
                            fade = frame * 409;
                            SetFarColor(0, 0, 0);
                            DpqColor(&g_MagicRingBaseColor, fade, &g_MagicRingColor);
                            DpqColor(&g_MagicRingFadeColor, fade, &g_MagicRingFarColor);
                        } else {
                            slot->state = EFFECT_DONE;
                        }
                    }
                }
            }
        }
        slot->frame++;
    }
}

void MagicSpawnLightRing(void) {
    HadesRibbonEffect* slot;
    HadesRibbonEffect* child;

    if (!g_BattlePaused) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        if (slot->frame == 8) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateLightRing)];
            child->rise = -3400;
            child->pos.vx = child->pos.vz = 0;
            child->pos.vy = 0;
            child->index = 31;
            g_MagicRingBufs[31].head = g_MagicRingBufs[31].tail = g_MagicRingBufs[31].count = 0;
            g_MagicRingBufs[31].capacity = 5;
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}
