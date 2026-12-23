//! PSYQ=3.3 CC1=2.6.3
#include "tifa_trail.h"

extern TifaTrailEffect g_BattleEffectSlots[];

// Final Heaven has the same trail a little further from the fist.
#ifdef TIFA_FINAL_HEAVEN
#define MagicDrawSweepTrail MagicDrawFinalHeavenTrail
#define SWEEP_DEPTH -130
#else
#define SWEEP_DEPTH -80
#endif

void MagicDrawSweepTrail(void) {
    TifaDrawCtx* ctx = TIFA_CTX;
    TifaTrailEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicTrail* middle = &g_MagicTrails[effect->trail];
    MagicTrail* left = &g_MagicTrails[effect->trail + 1];
    MagicTrail* right = &g_MagicTrails[effect->trail + 2];
    SVECTOR* middlePoints = g_MagicTrailPoints[effect->trail];
    SVECTOR* leftPoints = g_MagicTrailPoints[effect->trail + 1];
    SVECTOR* rightPoints = g_MagicTrailPoints[effect->trail + 2];
    s32 i;
    s32 next;
    s32 step;
    s32 count;

    if (!g_BattlePaused && effect->frame < effect->duration) {
        ctx->center.vx = -170;
        ctx->center.vy = 0;
        ctx->center.vz = SWEEP_DEPTH;
        MagicTransformPoint(&g_BattleModels[g_MagicCaster].boneTransforms[32].m, &ctx->center, &middlePoints[middle->write]);
        MagicTrailPush(middle, &middlePoints[middle->write]);
        ctx->center.vx = -110;
        ctx->center.vy = -120;
        ctx->center.vz = SWEEP_DEPTH;
        MagicTransformPoint(&g_BattleModels[g_MagicCaster].boneTransforms[32].m, &ctx->center, &leftPoints[left->write]);
        MagicTrailPush(left, &leftPoints[left->write]);
        ctx->center.vx = -110;
        ctx->center.vy = 120;
        ctx->center.vz = SWEEP_DEPTH;
        MagicTransformPoint(&g_BattleModels[g_MagicCaster].boneTransforms[32].m, &ctx->center, &rightPoints[right->write]);
        MagicTrailPush(right, &rightPoints[right->write]);
    }
    if (effect->frame == 0) {
        effect->frame++;
        return;
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    *(s32*)&ctx->u.trail[0].far = 0x201010;
    ctx->u.trail[0].color = ctx->u.trail[0].cur = 0x60000;
    *(s32*)&ctx->u.trail[1].far = 0x785858;
    ctx->u.trail[1].color = ctx->u.trail[1].cur = 0x280202;
    i = middle->read;
    count = middle->count - 1;
    MagicProjectTri(ctx, left->points[i], right->points[i], middle->points[i]);
    for (step = 1; step <= count; step++) {
        if (i >= middle->length) {
            i = 0;
        }
        next = i + 1;
        if (next >= middle->length) {
            next = 0;
        }
        ctx->prevSxy0 = ctx->sxy0;
        ctx->prevSxy1 = ctx->sxy1;
        ctx->prevSxy2 = ctx->sxy2;
        ctx->prevOtz = ctx->otz;
        ctx->u.trail[0].prev = ctx->u.trail[0].cur;
        ctx->u.trail[1].prev = ctx->u.trail[1].cur;
        MagicProjectTri(ctx, left->points[next], right->points[next], middle->points[next]);
        MagicAddBladeSegment(ctx, step, count);
        i++;
    }
    if (!g_BattlePaused) {
        if (effect->frame >= effect->duration) {
            middle->read++;
            left->read++;
            right->read++;
            middle->count--;
            left->count--;
            right->count--;
            if (middle->read >= middle->length) {
                middle->read = left->read = right->read = 0;
            }
            if (middle->count == 0) {
                effect->startFrame = EFFECT_DONE;
            }
        }
        effect->frame++;
    }
}
