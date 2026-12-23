//! PSYQ=3.3 CC1=2.6.3

#include "cross.h"

// How often a flash appears near the end.
#ifndef CROSS_FLASH_INTERVAL
#define CROSS_FLASH_INTERVAL 2
#endif

extern ModelRenderDesc g_MagicBurst;
extern VECTOR g_MagicBurstScale;
extern s32 g_MagicBurstModel[];
extern s32 g_MagicBurstGlowModel[];
extern SpriteRenderDesc g_MagicFallingLight;
extern ModelRenderDesc g_MagicCrystal;
extern u_long g_MagicTexture[];
extern SVECTOR g_MagicTargetCenter;
extern s16 g_MagicTargets;
void MagicDrawSequence(void);

// Where a crystal hits the ground: two models that grow and fade for twenty frames.
void MagicDrawBurst(void) {
    MagicCrossEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR rotation;
    MATRIX view;
    MATRIX world;

    rotation.vx = 0;
    rotation.vy = effect->frame << 8;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &world);
    g_MagicBurstScale.vx = g_MagicBurstScale.vy = g_MagicBurstScale.vz = effect->frame * 512 + 0x1000;
    ScaleMatrix(&world, &g_MagicBurstScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicBurst.color = 128 - effect->frame * 6;
    g_MagicBurst.flags = MODEL_NO_CULL | MODEL_SEMI_TRANS;
    g_MagicBurst.model = g_MagicBurstModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBurst, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicBurst.model = g_MagicBurstGlowModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBurst, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// A light that spirals down and flickers in size.
void MagicDrawFallingLight(void) {
    MagicCrossEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR pos;
    s16 level;

    level = 8;
    if (effect->frame >= 22) {
        level = 30 - effect->frame;
    }
    pos.vx = (rsin(effect->angle) * effect->radius) >> 12;
    pos.vz = (rcos(effect->angle) * effect->radius) >> 12;
    pos.vx += effect->pos.vx;
    pos.vz += effect->pos.vz;
    pos.vy = effect->pos.vy;
    BattleSetBillboardMatrix(&pos, (s16)(((rsin(effect->frame * 0x300) << 11) >> 12) + 0x1000), 0);
    g_MagicFallingLight.color.r = g_MagicFallingLight.color.g = g_MagicFallingLight.color.b = level * 16;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicFallingLight, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->pos.vy += 133;
        effect->angle += 64 - effect->kind * 128;
        if (++effect->frame == 30) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// A crystal on the same path, tumbling.
void MagicDrawCrystal(void) {
    MagicCrossEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicCrossEffect* burst;
    VECTOR scale;
    MATRIX view;
    MATRIX world;
    SVECTOR pos;
    SVECTOR rotation;

    pos.vx = (rsin(effect->angle) * effect->radius) >> 12;
    pos.vz = (rcos(effect->angle) * effect->radius) >> 12;
    pos.vx += effect->pos.vx;
    pos.vz += effect->pos.vz;
    pos.vy = effect->pos.vy;
    rotation.vx = effect->frame << 8;
    rotation.vy = effect->frame << 9;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &world);
    scale.vx = scale.vy = scale.vz = 0x1000;
    ScaleMatrix(&world, &scale);
    world.t[0] = pos.vx;
    world.t[1] = pos.vy;
    world.t[2] = pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCrystal, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy += 133;
        effect->angle += 64 - effect->kind * 128;
        if (++effect->frame == 30) {
            burst = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
            burst->pos.vx = pos.vx;
            burst->pos.vy = pos.vy;
            burst->pos.vz = pos.vz;
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Lights and crystals rain down between the targets, then flashes surround each of them.
void MagicUpdateCross(void) {
    MagicCrossEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicCrossEffect* child;
    SVECTOR unused; // the original reserves this space
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= 0 && effect->frame < 30) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFallingLight)];
            child->pos.vx = g_MagicTargetCenter.vx;
            child->pos.vy = -4000;
            child->pos.vz = g_MagicTargetCenter.vz;
            child->angle = rand() % 0x1000;
            child->radius = rand() % 4000;
            child->kind = i;
        }
    }
    if (effect->frame >= 15 && effect->frame < 30 && effect->frame % 2 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCrystal)];
        child->pos.vx = g_MagicTargetCenter.vx;
        child->pos.vy = -4000;
        child->pos.vz = g_MagicTargetCenter.vz;
        child->angle = rand() % 0x1000;
        child->radius = rand() % 4000;
        child->kind = rand() & 1;
    }
    if (effect->frame >= 21 && effect->frame < 60) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawSequence)];
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                child->pos.vx += rand() % 1000 - 500;
                child->pos.vy += rand() % 1000 - 500;
                child->pos.vz += rand() % 1000 - 500;
                child->kind = 0;
            }
        }
    }
    if (effect->frame == 70) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
        BattlePlaySoundAtActor(0xFA, -1, 0x40);
    }
    if (effect->frame >= 67 && effect->frame < 74 && effect->frame % CROSS_FLASH_INTERVAL == 0) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawSequence)];
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                child->pos.vx += rand() % 1400 - 700;
                child->pos.vy += rand() % 1400 - 700;
                child->pos.vz += rand() % 1400 - 700;
                child->kind = 5;
                child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawSequence)];
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                child->pos.vx += rand() % 600 - 300;
                child->pos.vy += rand() % 600 - 300;
                child->pos.vz += rand() % 600 - 300;
                child->kind = rand() % 4 + 1;
            }
        }
    }
    if (++effect->frame == 80) {
        BattleFixedPointRampUpdateInit(0, 20);
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targetMask, s32 caster) {
    MagicCrossEffect* effect;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targetMask;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateCross)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleEntityGetCenter(targetMask, &g_MagicTargetCenter);
    BattlePlaySoundAtActor(0x123, caster, 0x40);
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    BattleFixedPointRampUpdateInit(0x1000, 20);
    BattleEffectRegister(MagicFlipPage);
}
