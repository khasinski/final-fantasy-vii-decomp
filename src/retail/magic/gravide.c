//! PSYQ=3.3 CC1=2.6.3

#include "effect.h"

// Demi (Gravide).

#define FLIGHT_FRAMES 8
#define STEPS_PER_FRAME 3
#define FLIGHT_STEPS (FLIGHT_FRAMES * STEPS_PER_FRAME)
#define HIT_LIFETIME 36
#define FIELD_FRAME_COUNT 12

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 scaleStep;
    s16 target;
    s16 pad1A[3];
} MagicGravideEffect;

extern MagicGravideEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicBall;
extern SpriteRenderDesc g_MagicSphere;
extern SpriteRenderDesc g_MagicField;

// The ball in flight and its afterimages.
void MagicDrawBall(void) {
    MagicGravideEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 depth;

    g_MagicBall.frameIndex = effect->frame;
    depth = BattleSetBillboardMatrix(&effect->pos, 0x800, 0)->t[2];
    if (depth > 0) {
        BattleAddDrawModePrim((u_long*)g_cDb->ot[depth >> 4], 0x20);
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBall, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        effect->frame += STEPS_PER_FRAME;
        if (effect->frame >= 5) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The sphere around the target: it grows, slows down and shrinks again.
void MagicDrawSphere(void) {
    MagicGravideEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 depth;

    depth = BattleSetBillboardMatrix(&effect->pos, effect->scale, -(effect->scale >> 4))->t[2];
    if (depth > 0) {
        BattleAddDrawModePrim((u_long*)g_cDb->ot[depth >> 4], 0x20);
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSphere, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        effect->scale += effect->scaleStep;
        effect->scaleStep -= 40;
        effect->frame++;
        if (effect->frame >= HIT_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawField(void) {
    MagicGravideEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicField.frameIndex = effect->frame % FIELD_FRAME_COUNT;
    BattleSetBillboardMatrix(&effect->pos, 0x1000, -200);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicField, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= HIT_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Flies to the target in three steps a frame, leaving a ball after each.
void MagicUpdateGravide(void) {
    MagicGravideEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicGravideEffect* child;

    if (g_BattlePaused) {
        return;
    }
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBall)];
    child->pos = effect->pos;
    child->frame = 2;
    effect->pos.vx += effect->velocity.vx;
    effect->pos.vy += effect->velocity.vy;
    effect->pos.vz += effect->velocity.vz;
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBall)];
    child->pos = effect->pos;
    child->frame = 1;
    effect->pos.vx += effect->velocity.vx;
    effect->pos.vy += effect->velocity.vy;
    effect->pos.vz += effect->velocity.vz;
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBall)];
    child->pos = effect->pos;
    effect->pos.vx += effect->velocity.vx;
    effect->pos.vy += effect->velocity.vy;
    effect->pos.vz += effect->velocity.vz;
    if (++effect->frame >= FLIGHT_FRAMES) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawField)];
        child->pos = effect->pos;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSphere)];
        child->pos = effect->pos;
        child->scale = 0x200;
        child->scaleStep = 720;
        BattleQueueTargetImpact(effect->target);
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_BattleModels[effect->target].rootTrans), 0x1E);
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicAttachTarget(s32 target, s32 caster) {
    MagicGravideEffect* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateGravide)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
    effect->velocity.vx = (effect->velocity.vx - effect->pos.vx) / FLIGHT_STEPS;
    effect->velocity.vy = (effect->velocity.vy - effect->pos.vy) / FLIGHT_STEPS;
    effect->velocity.vz = (effect->velocity.vz - effect->pos.vz) / FLIGHT_STEPS;
    BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_BattleModels[caster].rootTrans), 0x50);
}
