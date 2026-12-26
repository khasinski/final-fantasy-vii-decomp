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
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 scaleStep;
    s16 target;
    char pad[6];
} MagicGravityEffect;

extern MagicGravityEffect g_BattleEffectSlots[];

u_long g_MagicTexture[] = {
#include "magic_gravide/g_MagicTexture.inc"
};
SpriteRenderDesc g_MagicOrb = {&g_MagicTexture[32816], {128, 128, 128, 46}, 0, 0};
SpriteRenderDesc g_MagicSphere = {&g_MagicTexture[32848], {128, 128, 128, 44}, 1, 0};
SpriteRenderDesc g_MagicLightning = {&g_MagicTexture[32862], {128, 128, 128, 44}, 0, 0};

// The ball in flight and its afterimages.
static void MagicDrawOrb(void) {
    MagicGravityEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 depth;

    g_MagicOrb.frameIndex = effect->frame;
    depth = BattleSetBillboardMatrix(&effect->pos, 0x800, 0)->t[2];
    if (depth > 0) {
        // Takes the content of the bucket for its address, a bug of the original.
        BattleAddDrawModePrim((u_long*)g_CurrentDb->ot[depth >> 4], 0x20);
        g_BattlePrim = BattleSpriteAnimAdd(&g_MagicOrb, g_CurrentDb->ot, 12, g_BattlePrim);
    }
    if (g_BattlePaused == 0) {
        effect->frame += STEPS_PER_FRAME;
        if (effect->frame >= BALL_FRAME_COUNT) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The sphere around the target: it grows, slows down and shrinks again.
static void MagicDrawSphere(void) {
    MagicGravityEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 depth;

    depth = BattleSetBillboardMatrix(&effect->pos, effect->scale, -(effect->scale >> 4))->t[2];
    if (depth > 0) {
        // Takes the content of the bucket for its address, a bug of the original.
        BattleAddDrawModePrim((u_long*)g_CurrentDb->ot[depth >> 4], 0x20);
        g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSphere, g_CurrentDb->ot, 12, g_BattlePrim);
    }
    if (g_BattlePaused == 0) {
        effect->scale += effect->scaleStep;
        effect->scaleStep -= 40;
        effect->frame++;
        if (effect->frame >= HIT_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Arcs of lightning around the sphere.
static void MagicDrawLightning(void) {
    MagicGravityEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicLightning.frameIndex = effect->frame % LIGHTNING_FRAME_COUNT;
    BattleSetBillboardMatrix(&effect->pos, 0x1000, -200);
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicLightning, g_CurrentDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->frame++;
        if (effect->frame >= HIT_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Flies to the target in three steps a frame, leaving a ball before each.
static void MagicUpdateShot(void) {
    MagicGravityEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicGravityEffect* child;

    if (g_BattlePaused != 0) {
        return;
    }
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawOrb)];
    child->pos = effect->pos;
    child->frame = 2;
    effect->pos.vx += effect->velocity.vx;
    effect->pos.vy += effect->velocity.vy;
    effect->pos.vz += effect->velocity.vz;
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawOrb)];
    child->pos = effect->pos;
    child->frame = 1;
    effect->pos.vx += effect->velocity.vx;
    effect->pos.vy += effect->velocity.vy;
    effect->pos.vz += effect->velocity.vz;
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawOrb)];
    child->pos = effect->pos;
    effect->pos.vx += effect->velocity.vx;
    effect->pos.vy += effect->velocity.vy;
    effect->pos.vz += effect->velocity.vz;
    if (++effect->frame >= FLIGHT_FRAMES) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawLightning)];
        child->pos = effect->pos;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSphere)];
        child->pos = effect->pos;
        child->scale = 0x200;
        child->scaleStep = 720;
        *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->target;
        effect->startFrame = EFFECT_DONE;
    }
}

// Same as MagicAttachTarget for a single target, with its own texture
// load and no sound; nothing calls it.
void MagicAttachSingleTarget(s32 target, s32 caster) {
    MagicGravityEffect* effect;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateShot)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
    effect->velocity.vx = (effect->velocity.vx - effect->pos.vx) / FLIGHT_STEPS;
    effect->velocity.vy = (effect->velocity.vy - effect->pos.vy) / FLIGHT_STEPS;
    effect->velocity.vz = (effect->velocity.vz - effect->pos.vz) / FLIGHT_STEPS;
}

static void MagicAttachTarget(s32 target, s32 caster) {
    MagicGravityEffect* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateShot)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
    effect->velocity.vx = (effect->velocity.vx - effect->pos.vx) / FLIGHT_STEPS;
    effect->velocity.vy = (effect->velocity.vy - effect->pos.vy) / FLIGHT_STEPS;
    effect->velocity.vz = (effect->velocity.vz - effect->pos.vz) / FLIGHT_STEPS;
    BattlePlaySoundCentered(SFX_GRAVIDE_2);
}

void MAGIC_Gravide(s32 targetMask, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 30, MagicAttachTarget);
}
