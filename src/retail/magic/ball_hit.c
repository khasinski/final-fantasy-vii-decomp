//! PSYQ=3.3 CC1=2.6.3

#include "ball.h"

// Body part of the caster the ball comes from.
#ifndef BALL_PART
#define BALL_PART 8
#endif

extern BattleSpriteDesc g_MagicBallRing;
extern SpriteRenderDesc g_MagicBallSparks;

// A turning ring of sixteen lights: 5 frames in, 15 frames bright, 5 frames out.
void MagicDrawBallRing(void) {
    MagicBallEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR pos;
    SVECTOR unused; // the original reserves this space
    MATRIX rotation;
    s32 frame = effect->frame;
    s32 angle;
    s32 i;

    if (frame < 5) {
        g_MagicBallRing.r = g_MagicBallRing.g = g_MagicBallRing.b = frame * 128 / 5;
    } else {
        frame -= 5;
        if (frame < 15) {
            g_MagicBallRing.r = g_MagicBallRing.g = g_MagicBallRing.b = 128;
        } else {
            frame -= 15;
            if (frame < 5) {
                g_MagicBallRing.r = g_MagicBallRing.g = g_MagicBallRing.b = -(frame * 128) / 5 + 128;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    for (i = 0; i < 16; i++) {
        angle = i << 8;
        pos.vx = (rsin(angle) * 500) >> 12;
        pos.vy = (rcos(angle) * 500) >> 12;
        pos.vz = 0;
        RotMatrixYXZ(&effect->velocity, &rotation);
        ApplyMatrixSV(&rotation, &pos, &pos);
        pos.vx += effect->pos.vx;
        pos.vy += effect->pos.vy;
        pos.vz += effect->pos.vz;
        BattleSetBillboardMatrix(&pos, 0x600, effect->depthBias);
        g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicBallRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        effect->velocity.vx += 0x50;
        effect->velocity.vy += 0x40;
        effect->velocity.vz += 0x50;
        effect->frame++;
    }
}

void MagicDrawBallSparks(void) {
    MagicBallEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = effect->frame;

    if (frame < 5) {
        g_MagicBallSparks.color.r = g_MagicBallSparks.color.g = g_MagicBallSparks.color.b = frame * 128 / 5;
    } else {
        frame -= 5;
        if (frame < 35) {
            g_MagicBallSparks.color.r = g_MagicBallSparks.color.g = g_MagicBallSparks.color.b = 128;
        } else {
            frame -= 35;
            if (frame < 5) {
                g_MagicBallSparks.color.r = g_MagicBallSparks.color.g = g_MagicBallSparks.color.b = -(frame * 128) / 5 + 128;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    g_MagicBallSparks.frameIndex = effect->frame % 12;
    BattleSetBillboardMatrix(&effect->pos, 0x2000, effect->depthBias);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBallSparks, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Throw the ball, and surround the target with light when it arrives.
void MagicUpdateHit(void) {
    MagicBallEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicBallEffect* child;
    SVECTOR pos;
    SVECTOR unused; // the original reserves this space

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBall)];
        BattleGetPartPosition(effect->caster, g_BattleModels[effect->caster].boneIndices[BALL_PART], &child->pos);
        BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &pos);
        child->velocity.vx = (pos.vx - child->pos.vx) / 8;
        child->velocity.vy = (pos.vy - child->pos.vy) / 8;
        child->velocity.vz = (pos.vz - child->pos.vz) / 8;
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&child->pos), 0x50);
    }
    if (effect->frame == 8) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBallGlow)];
        BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
        child->depthBias = -g_BattleModels[effect->target].collisionRadius;
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&child->pos), 0x4B);
    }
    if (effect->frame == 8) {
        BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &pos);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBallRing)];
        child->pos = pos;
        child->depthBias = -g_BattleModels[effect->target].collisionRadius;
        child->velocity.vx = child->velocity.vy = child->velocity.vz = 0;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBallRing)];
        child->pos = pos;
        child->depthBias = -g_BattleModels[effect->target].collisionRadius;
        child->velocity.vx = 0;
        child->velocity.vy = 0x400;
        child->velocity.vz = 0;
    }
    if (effect->frame == 8) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBallSparks)];
        BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
        child->depthBias = -g_BattleModels[effect->target].collisionRadius;
    }
    if (effect->frame == 8) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame >= 8) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
