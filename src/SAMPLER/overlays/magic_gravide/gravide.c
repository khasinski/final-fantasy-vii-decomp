//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Demi (グラビデ / Gravide).

#define BALL_FRAME_COUNT 5
#define FLIGHT_FRAMES 8
#define STEPS_PER_FRAME 3
#define FLIGHT_STEPS (FLIGHT_FRAMES * STEPS_PER_FRAME)
#define HIT_LIFETIME 36
#define LIGHTNING_FRAME_COUNT 12

typedef struct {
    s16 StartFrame;
    s16 AnimationFrame;
    SVECTOR Pos;
    SVECTOR Velocity;
    s16 Scale;
    s16 ScaleStep;
    s16 TargetIndex;
    char pad[6];
} GravideData;

extern GravideData g_BattleEffectSlots[];

u_long gravide_texture[] = {
#include "magic_gravide/gravide_texture.inc"
};
SpriteRenderDesc gravide_ball_desc = {&gravide_texture[32816], {128, 128, 128, 46}, 0, 0};
SpriteRenderDesc gravide_sphere_desc = {&gravide_texture[32848], {128, 128, 128, 44}, 1, 0};
SpriteRenderDesc gravide_lightning_desc = {&gravide_texture[32862], {128, 128, 128, 44}, 0, 0};

// The ball in flight and its afterimages.
static void GravideRenderBall(void) {
    GravideData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 depth;

    gravide_ball_desc.frameIndex = effect->AnimationFrame;
    depth = BattleSetBillboardMatrix(&effect->Pos, 0x800, 0)->t[2];
    if (depth > 0) {
        // Takes the content of the bucket for its address, a bug of the original.
        BattleAddDrawModePrim((u_long*)g_cDb->ot[depth >> 4], 0x20);
        g_BattlePrim = BattleSpriteAnimAdd(&gravide_ball_desc, g_cDb->ot, 12, g_BattlePrim);
    }
    if (g_BattlePaused == 0) {
        effect->AnimationFrame += STEPS_PER_FRAME;
        if (effect->AnimationFrame >= BALL_FRAME_COUNT) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

// The sphere around the target: it grows, slows down and shrinks again.
static void GravideRenderSphere(void) {
    GravideData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 depth;

    depth = BattleSetBillboardMatrix(&effect->Pos, effect->Scale, -(effect->Scale >> 4))->t[2];
    if (depth > 0) {
        // Takes the content of the bucket for its address, a bug of the original.
        BattleAddDrawModePrim((u_long*)g_cDb->ot[depth >> 4], 0x20);
        g_BattlePrim = BattleSpriteAnimAdd(&gravide_sphere_desc, g_cDb->ot, 12, g_BattlePrim);
    }
    if (g_BattlePaused == 0) {
        effect->Scale += effect->ScaleStep;
        effect->ScaleStep -= 40;
        effect->AnimationFrame++;
        if (effect->AnimationFrame >= HIT_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

// Arcs of lightning around the sphere.
static void GravideRenderLightning(void) {
    GravideData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    gravide_lightning_desc.frameIndex = effect->AnimationFrame % LIGHTNING_FRAME_COUNT;
    BattleSetBillboardMatrix(&effect->Pos, 0x1000, -200);
    g_BattlePrim = BattleSpriteAnimAdd(&gravide_lightning_desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
        if (effect->AnimationFrame >= HIT_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

// Flies to the target in three steps a frame, leaving a ball before each.
static void GravideAnimationUpdate(void) {
    GravideData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    GravideData* child;

    if (g_BattlePaused != 0) {
        return;
    }
    child = &g_BattleEffectSlots[BattleEffectRegister(GravideRenderBall)];
    child->Pos = effect->Pos;
    child->AnimationFrame = 2;
    effect->Pos.vx += effect->Velocity.vx;
    effect->Pos.vy += effect->Velocity.vy;
    effect->Pos.vz += effect->Velocity.vz;
    child = &g_BattleEffectSlots[BattleEffectRegister(GravideRenderBall)];
    child->Pos = effect->Pos;
    child->AnimationFrame = 1;
    effect->Pos.vx += effect->Velocity.vx;
    effect->Pos.vy += effect->Velocity.vy;
    effect->Pos.vz += effect->Velocity.vz;
    child = &g_BattleEffectSlots[BattleEffectRegister(GravideRenderBall)];
    child->Pos = effect->Pos;
    effect->Pos.vx += effect->Velocity.vx;
    effect->Pos.vy += effect->Velocity.vy;
    effect->Pos.vz += effect->Velocity.vz;
    if (++effect->AnimationFrame >= FLIGHT_FRAMES) {
        child = &g_BattleEffectSlots[BattleEffectRegister(GravideRenderLightning)];
        child->Pos = effect->Pos;
        child = &g_BattleEffectSlots[BattleEffectRegister(GravideRenderSphere)];
        child->Pos = effect->Pos;
        child->Scale = 0x200;
        child->ScaleStep = 720;
        *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->TargetIndex;
        effect->StartFrame = EFFECT_DONE;
    }
}

// Same as GravideAttachToTarget for a single target, with its own texture
// load and no sound; nothing calls it.
void GravideAttachToSingleTarget(s32 target, s32 caster) {
    GravideData* effect;

    BattleSetLoadTimToVram(gravide_texture, 0, 0, 0);
    effect = &g_BattleEffectSlots[BattleEffectRegister(GravideAnimationUpdate)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0], &effect->Pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->Velocity);
    effect->TargetIndex = target;
    effect->Velocity.vx = (effect->Velocity.vx - effect->Pos.vx) / FLIGHT_STEPS;
    effect->Velocity.vy = (effect->Velocity.vy - effect->Pos.vy) / FLIGHT_STEPS;
    effect->Velocity.vz = (effect->Velocity.vz - effect->Pos.vz) / FLIGHT_STEPS;
}

static void GravideAttachToTarget(s32 target, s32 caster) {
    GravideData* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(GravideAnimationUpdate)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0], &effect->Pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->Velocity);
    effect->TargetIndex = target;
    effect->Velocity.vx = (effect->Velocity.vx - effect->Pos.vx) / FLIGHT_STEPS;
    effect->Velocity.vy = (effect->Velocity.vy - effect->Pos.vy) / FLIGHT_STEPS;
    effect->Velocity.vz = (effect->Velocity.vz - effect->Pos.vz) / FLIGHT_STEPS;
    BattlePlaySoundCentered(SFX_LEVIATHAN_LOW_CHAN);
}

void MAGIC_Gravide(s32 targetMask, s32 caster) {
    BattleSetLoadTimToVram(gravide_texture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 30, GravideAttachToTarget);
}
