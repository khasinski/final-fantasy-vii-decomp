//! PSYQ=3.3 CC1=2.6.3

#include "drain.h"

#define ORB_FLIGHT_FRAMES 20
#define SWIRLS_END 50 // the orb fades from here on
#define ORB_FADE_STEP 6
#define SOULS_START 38
#define SOULS_END 44

#define SOUL_GROW_FRAMES 30
#define SOUL_ARRIVE_FRAME 40
#define SOUL_FRAMES 60

#define GLINTS_START 87
#define HIT_FRAME 90
#define GLINTS_END 102
#define ATTACK_FRAMES 110

#ifndef DRAIN_SOUND
#define DRAIN_SOUND 0x1F
#endif

extern SpriteRenderDesc g_MagicSoul;
extern SpriteAnim g_MagicSoulAnimation;

extern s16 g_MagicOrbColor;
extern VECTOR g_MagicOrbScale;
extern ModelRenderDesc g_MagicOrb;
extern u_long g_MagicTexture[];

// A soul leaves the orb for the caster and scatters into sparks and drops.
void MagicDrawSoul(void) {
    MagicDrainEffect* effect = CURRENT_EFFECT;
    MagicDrainEffect* child;
    SVECTOR pos;

    pos.vx = effect->pos.vx + ((rsin(effect->angle) * effect->radius) >> 12);
    pos.vy = effect->pos.vy + ((rcos(effect->angle) * effect->radius) >> 12);
    pos.vz = effect->pos.vz;
    BattleSetBillboardMatrix(&pos, (s16)(effect->scale * 5 / effect->target), 0);
    g_MagicSoul.frameIndex = effect->frame % g_MagicSoulAnimation.frameCount;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSoul, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < SOUL_GROW_FRAMES) {
            effect->scale += 0xC0;
        }
        if (effect->frame >= SOUL_GROW_FRAMES && effect->frame < SOUL_ARRIVE_FRAME) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
            effect->height += 0xCC;
            effect->radius = (rsin(effect->height) * 400) >> 12;
            effect->angle += 0x200;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpactExact)];
            child->pos.vx = effect->pos.vx + rand() % 800 - 400;
            child->pos.vy = effect->pos.vy + rand() % 800 - 400;
            child->pos.vz = effect->pos.vz + rand() % 800 - 400;
        }
        if (effect->frame > SOUL_ARRIVE_FRAME) {
            effect->scale -= 0x100;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDrop)];
            child->pos.vx = effect->pos.vx + rand() % 600 - 300;
            child->pos.vy = effect->pos.vy + rand() % 600 - 300;
            child->pos.vz = effect->pos.vz + rand() % 600 - 300;
            child->angle = rand() & 1;
        }
        effect->frame++;
        if (effect->frame == SOUL_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The spinning orb over the target. It releases three souls.
void MagicDrawOrb(void) {
    MATRIX world;
    MATRIX view;
    ModelRenderDesc desc = g_MagicOrb;
    SVECTOR rotation;
    MagicDrainEffect* effect = CURRENT_EFFECT;
    MagicDrainEffect* child;
    s16 i;

    rotation.vx = rotation.vz = 0;
    rotation.vy = effect->frame << 7;
    RotMatrixYXZ(&rotation, &world);
    ScaleMatrix(&world, &g_MagicOrbScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    desc.color = g_MagicOrbColor;
    desc.clut = effect->frame % 5 * 0xC0;
    g_MagicPrimBuffer = BattleModelAddPrims(&desc, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < ORB_FLIGHT_FRAMES) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
            g_MagicOrbColor += ORB_FADE_STEP;
        }
        if (effect->frame >= ORB_FLIGHT_FRAMES && effect->frame < SWIRLS_END) {
            for (i = 0; i < 1; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSwirl)];
                child->pos.vx = effect->pos.vx;
                child->pos.vy = effect->pos.vy;
                child->pos.vz = effect->pos.vz;
                child->angle = rand() & 0xFFF;
                child->radius = 1000;
                child->height = 1000;
            }
        }
        if (effect->frame >= SOULS_START && effect->frame < SOULS_END && effect->frame % 2 == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSoul)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy - 500;
            child->pos.vz = effect->pos.vz;
            child->velocity.vx = -effect->velocity.vx << 1;
            child->velocity.vy = -effect->velocity.vy << 1;
            child->velocity.vz = -effect->velocity.vz << 1;
            child->scale = 0x100;
            child->radius = child->height = 0;
            child->target = (effect->frame - SOULS_START) / 2 + 5;
        }
        if (effect->frame > SWIRLS_END) {
            g_MagicOrbColor -= ORB_FADE_STEP;
            if (g_MagicOrbColor == 0) {
                effect->startFrame = EFFECT_DONE;
            }
        }
        effect->frame++;
    }
}

// Send the orb to the target, then hit the target and light up the caster.
void MagicUpdateDrain(void) {
    MagicDrainEffect* effect = CURRENT_EFFECT;
    MagicDrainEffect* child;
    s32 y;
    s16 i;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawOrb)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy - 400;
            child->pos.vz = effect->pos.vz;
            child->velocity.vx = (effect->velocity.vx - child->pos.vx) / ORB_FLIGHT_FRAMES;
            y = child->pos.vy + 800;
            child->velocity.vy = (effect->velocity.vy - y) / ORB_FLIGHT_FRAMES;
            child->velocity.vz = (effect->velocity.vz - child->pos.vz) / ORB_FLIGHT_FRAMES;
        }
        if (effect->frame == HIT_FRAME) {
            BattleQueueTargetImpact(effect->target);
            BattlePlaySoundAtActor(DRAIN_SOUND, effect->caster, AKAO_PAN_CENTER);
        }
        if (effect->frame >= GLINTS_START && effect->frame < GLINTS_END) {
            for (i = 0; i < 4; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpact)];
                BattleGetPartPosition(effect->caster, rand() % g_BattleModels[effect->caster].numBones, &child->pos);
                child->pos.vx += rand() % 600 - 300;
                child->pos.vy += rand() % 600 - 300;
                child->pos.vz += rand() % 600 - 300;
            }
        }
        effect->frame++;
        if (effect->frame == ATTACK_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicAttachTarget(s32 target, s32 caster) {
    MagicDrainEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDrain)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
    effect->caster = caster;
}

void MagicStart(s32 targetMask, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 4, MagicAttachTarget);
    BattlePlaySoundAtActor(0x7E, caster, AKAO_PAN_CENTER);
}
