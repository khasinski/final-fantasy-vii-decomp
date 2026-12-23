//! PSYQ=3.3 CC1=2.6.3

#include "drain.h"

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
    MagicDrainEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicDrainEffect* child;
    SVECTOR pos;

    pos.vx = effect->pos.vx + ((rsin(effect->angle) * effect->radius) >> 12);
    pos.vy = effect->pos.vy + ((rcos(effect->angle) * effect->radius) >> 12);
    pos.vz = effect->pos.vz;
    BattleSetBillboardMatrix(&pos, (s16)(effect->scale * 5 / effect->target), 0);
    g_MagicSoul.frameIndex = effect->frame % g_MagicSoulAnimation.frameCount;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSoul, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 30) {
            effect->scale += 0xC0;
        }
        if (effect->frame >= 30 && effect->frame < 40) {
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
        if (effect->frame > 40) {
            effect->scale -= 0x100;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDrop)];
            child->pos.vx = effect->pos.vx + rand() % 600 - 300;
            child->pos.vy = effect->pos.vy + rand() % 600 - 300;
            child->pos.vz = effect->pos.vz + rand() % 600 - 300;
            child->angle = rand() & 1;
        }
        effect->frame++;
        if (effect->frame == 60) {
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
    MagicDrainEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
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
        if (effect->frame < 20) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
            g_MagicOrbColor += 6;
        }
        if (effect->frame >= 20 && effect->frame < 50) {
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
        if (effect->frame >= 38 && effect->frame < 44 && effect->frame % 2 == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSoul)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy - 500;
            child->pos.vz = effect->pos.vz;
            child->velocity.vx = -effect->velocity.vx << 1;
            child->velocity.vy = -effect->velocity.vy << 1;
            child->velocity.vz = -effect->velocity.vz << 1;
            child->scale = 0x100;
            child->radius = child->height = 0;
            child->target = (effect->frame - 38) / 2 + 5;
        }
        if (effect->frame > 50) {
            g_MagicOrbColor -= 6;
            if (g_MagicOrbColor == 0) {
                effect->startFrame = EFFECT_DONE;
            }
        }
        effect->frame++;
    }
}

// Send the orb to the target, then hit the target and light up the caster.
void MagicUpdateDrain(void) {
    MagicDrainEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicDrainEffect* child;
    s32 y;
    s16 i;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawOrb)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy - 400;
            child->pos.vz = effect->pos.vz;
            child->velocity.vx = (effect->velocity.vx - child->pos.vx) / 20;
            y = child->pos.vy + 800;
            child->velocity.vy = (effect->velocity.vy - y) / 20;
            child->velocity.vz = (effect->velocity.vz - child->pos.vz) / 20;
        }
        if (effect->frame == 90) {
            BattleQueueTargetImpact(effect->target);
            BattlePlaySoundAtActor(DRAIN_SOUND, effect->caster, 0x40);
        }
        if (effect->frame >= 87 && effect->frame < 102) {
            for (i = 0; i < 4; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpact)];
                BattleGetPartPosition(effect->caster, rand() % g_BattleModels[effect->caster].numBones, &child->pos);
                child->pos.vx += rand() % 600 - 300;
                child->pos.vy += rand() % 600 - 300;
                child->pos.vz += rand() % 600 - 300;
            }
        }
        effect->frame++;
        if (effect->frame == 110) {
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
    BattlePlaySoundAtActor(0x7E, caster, 0x40);
}
