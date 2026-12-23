//! PSYQ=3.3 CC1=2.6.3
#include "tifa_attack.h"

// The foot sweeps over the ground about the hip.
void MagicDrawWaterkickTrail(void) {
    TifaDrawCtx* ctx = TIFA_CTX;
    TifaTrailEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor].trail;
    MagicTrail* middle = &g_MagicTrails[effect->trail];
    MagicTrail* left = &g_MagicTrails[effect->trail + 1];
    MagicTrail* right = &g_MagicTrails[effect->trail + 2];
    SVECTOR* middlePoints = g_MagicTrailPoints[effect->trail];
    SVECTOR* leftPoints = g_MagicTrailPoints[effect->trail + 1];
    SVECTOR* rightPoints = g_MagicTrailPoints[effect->trail + 2];
    s32 i;
    VECTOR direction;

    if (!g_BattlePaused) {
        ctx->center.vx = 0;
        ctx->center.vy = 0;
        ctx->center.vz = 0;
        MagicTransformPoint(&g_BattleModels[g_MagicCaster].boneTransforms[TIFA_HIP].m, &ctx->center, &ctx->origin);
        ctx->origin.vy = 0;
        ctx->center.vx = 0;
        ctx->center.vy = 0;
        ctx->center.vz = 0;
        MagicTransformPoint(&g_BattleModels[g_MagicCaster].boneTransforms[TIFA_FOOT].m, &ctx->center, &ctx->outer);
        direction.vx = ctx->outer.vx - ctx->origin.vx;
        direction.vy = 0;
        direction.vz = ctx->outer.vz - ctx->origin.vz;
        VectorNormal(&direction, &direction);
        ctx->outer.vx += (direction.vx * 300) >> 12;
        ctx->outer.vz += (direction.vz * 300) >> 12;
        MagicPushArc2(middle, middlePoints, &ctx->outer, &ctx->origin, 0x80);
        ctx->center.vx = 0;
        ctx->center.vy = 0;
        ctx->center.vz = 0;
        MagicTransformPoint(&g_BattleModels[g_MagicCaster].boneTransforms[TIFA_FOOT].m, &ctx->center, &ctx->outer);
        ctx->outer.vy = -60;
        MagicPushArc2(left, leftPoints, &ctx->outer, &ctx->origin, 0x80);
        ctx->outer.vy = -10;
        MagicPushArc2(right, rightPoints, &ctx->outer, &ctx->origin, 0x80);
    }
    if (effect->frame == 0) {
        effect->frame++;
        return;
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    MagicDrawTrail(ctx, middle, left, right);
    if (effect->frame >= 12) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame >= effect->duration) {
            for (i = 0; i < 5; i++) {
                MagicShortenTrail(middle, left, right);
                if (middle->count == 0) {
                    effect->startFrame = EFFECT_DONE;
                    break;
                }
            }
        }
        effect->frame++;
    }
}
