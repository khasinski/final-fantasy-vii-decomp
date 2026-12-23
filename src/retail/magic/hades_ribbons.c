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

void MagicAddRibbonQuad(HadesDrawCtx* ctx, s32 step, s32 count);
void MagicAddRingQuads(HadesDrawCtx* ctx, s32 step, s32 count, s32 vertCount);
void MagicProjectTriangle(HadesDrawCtx* ctx, SVECTOR* v0, SVECTOR* v1, SVECTOR* v2);

// Projects the two edges of a ribbon at one of its points.
#define PROJECT_RIBBON_POINT(ctx, point)                                                                               \
    (ctx)->pos = *(point);                                                                                             \
    (ctx)->radVec.vx = (ctx)->pos.vx + (ctx)->left.vx;                                                                 \
    (ctx)->radVec.vy = (ctx)->pos.vy + (ctx)->left.vy;                                                                 \
    (ctx)->radVec.vz = (ctx)->pos.vz + (ctx)->left.vz;                                                                 \
    (ctx)->rotOut.vx = (ctx)->pos.vx + (ctx)->right.vx;                                                                \
    (ctx)->rotOut.vy = (ctx)->pos.vy + (ctx)->right.vy;                                                                \
    (ctx)->rotOut.vz = (ctx)->pos.vz + (ctx)->right.vz;                                                                \
    MagicProjectTriangle(ctx, &(ctx)->radVec, &(ctx)->rotOut, &(ctx)->radVec)

// A ribbon of light that rises out of the fog, wide in the middle of its life.
void MagicUpdateRibbon(void) {
    HadesRibbonEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    HadesDrawCtx* ctx = (HadesDrawCtx*)HADES_SCRATCHPAD;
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
        ctx->left.vx = 0;
        ctx->left.vy = 0;
        ctx->left.vz = -slot->distance;
        ApplyMatrixSV(&ctx->mat, &ctx->left, &ctx->left);
        ctx->left.vx += slot->pos.vx;
        ctx->left.vy += slot->pos.vy;
        ctx->left.vz += slot->pos.vz;
        for (i = 0; i < ring->capacity - 1; i++) {
            points[ring->head].vx = ctx->left.vx;
            points[ring->head].vy = ctx->left.vy;
            points[ring->head].vz = ctx->left.vz;
            MagicRingBufPush(ring, &points[ring->head]);
            ctx->left.vy += slot->rise;
        }
    }

    ctx->left.vx = -(slot->width >> 1);
    ctx->left.vy = 0;
    ctx->left.vz = 0;
    ctx->right.vx = slot->width >> 1;
    ctx->right.vy = 0;
    ctx->right.vz = 0;
    ApplyMatrixSV(&ctx->mat, &ctx->left, &ctx->left);
    ApplyMatrixSV(&ctx->mat, &ctx->right, &ctx->right);
    SetRotMatrix(&g_MagicWorldMat);
    SetTransMatrix(&g_MagicFogWorldMat);
    ctx->farColor = g_MagicRibbonFarColor;
    ctx->baseColor = ctx->color = g_MagicRibbonColor;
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
        ctx->prevColor = ctx->color;
        PROJECT_RIBBON_POINT(ctx, ring->entries[next]);
        MagicAddRibbonQuad(ctx, step, count);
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
    HadesDrawCtx* ctx = (HadesDrawCtx*)HADES_SCRATCHPAD;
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
        MagicRingBufPush(ring, &points[ring->head]);
    }
    if (slot->frame == 0) {
        slot->frame++;
        return;
    }


    ctx->farColor = *(s32*)&g_MagicRingFarColor;
    ctx->baseColor = ctx->color = *(s32*)&g_MagicRingColor;
    cur = ring->tail;
    count = ring->count - 1;
    ctx->pos = *ring->entries[cur];
    MagicBuildCircleVerts(ctx, &ctx->pos, 32, 3000);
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
        ctx->prevColor = ctx->color;
        ctx->pos = *ring->entries[next];
        for (j = 0; j < 32; j++) {
            g_MagicPrevCircleSxy[j] = g_MagicCircleSxy[j];
            g_MagicCircleVerts[j].vy = ctx->pos.vy;
        }
        MagicProjectRingVerts(ctx, 32);
        MagicAddRingQuads(ctx, i, count, 32);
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
