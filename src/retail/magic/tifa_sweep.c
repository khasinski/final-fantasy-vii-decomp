//! PSYQ=3.3 CC1=2.6.3
#include "tifa_trail.h"

void MagicDrawSweepTrail(void) {
    TifaDrawCtx* ctx = TIFA_CTX;
    TifaTrailEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor].trail;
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
        ctx->center.vz = -80;
        MagicTransformPoint(&g_BattleModels[g_MagicCaster].boneTransforms[32].m, &ctx->center, &middlePoints[middle->write]);
        MagicTrailPush(middle, &middlePoints[middle->write]);
        ctx->center.vx = -110;
        ctx->center.vy = -120;
        ctx->center.vz = -80;
        MagicTransformPoint(&g_BattleModels[g_MagicCaster].boneTransforms[32].m, &ctx->center, &leftPoints[left->write]);
        MagicTrailPush(left, &leftPoints[left->write]);
        ctx->center.vx = -110;
        ctx->center.vy = 120;
        ctx->center.vz = -80;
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

// Beat Rush: three punches, the first and the last with a trail.
void MagicUpdateBeatRush(void) {
    TifaDrawCtx* ctx;
    TifaHitEffect* effect;
    TifaEffect* added;
    s32 scale;
    s32 value;

    if (g_BattlePaused) {
        return;
    }
    effect = &g_BattleEffectSlots[g_BattleEffectCursor].hit;
    ctx = TIFA_CTX;
    if (effect->frame == 5 || effect->frame == 9 || effect->frame == 12) {
        added = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHitBurstA)];
        ctx->center.vx = 0;
        ctx->center.vy = 0;
        ctx->center.vz = -300;
        MagicTransformPoint(&g_BattleModels[g_MagicCaster].boneTransforms[32].m, &ctx->center, &added->hit.pos);
        added->hit.pos.vx += rand() % 100 - 50;
        added->hit.pos.vy += rand() % 100 - 50;
        added->hit.pos.vz += rand() % 100 - 50;
        scale = 0x1400;
        if (effect->frame == 12) {
            value = rand() % 1536 + 0x1000;
        } else {
            value = rand() % 2048 + 0xA00;
        }
        added->hit.scale = (scale * value) >> 12;
        added->hit.palette = 2;
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&added->hit.pos), 0x15B);
    }
    if (effect->frame == 1) {
        added = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSweepTrail)];
        added->trail.duration = 4;
        added->trail.trail = g_MagicNextTrail;
        MagicNewTrail(5);
        MagicNewTrail(5);
        MagicNewTrail(5);
    }
    if (effect->frame == 7) {
        added = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSweepTrail)];
        added->trail.duration = 6;
        added->trail.trail = g_MagicNextTrail;
        MagicNewTrail(7);
        MagicNewTrail(7);
        MagicNewTrail(7);
    }
    if (effect->frame == 5 || effect->frame == 12) {
        BattleSpawnPartFlickerEffect(g_MagicCaster);
        if (effect->frame == 12) {
            BattleQueueTargetImpact(effect->target);
        }
    }
    if (effect->frame >= 20) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
