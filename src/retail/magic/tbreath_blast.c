//! PSYQ=3.3 CC1=2.6.3
#include "tbreath.h"

extern ModelRenderDesc g_MagicRock;
extern s32* g_MagicRockModels[4];
extern VECTOR g_MagicRockScale;
extern SpriteRenderDesc g_MagicPebble;
extern ModelRenderDesc g_MagicBlast;
extern s32 g_MagicBlastDome[];
extern s32 g_MagicBlastRing[];
extern SVECTOR g_MagicBlastAngles;
extern VECTOR g_MagicBlastScale;
extern s16 g_MagicTargets;
extern u_long g_MagicTexture[];

// A turning rock that rises and fades.
void MagicDrawRock(void) {
    MATRIX world;
    MATRIX view;
    SVECTOR angles;
    MagicBreathEffect* effect = CURRENT_EFFECT;

    angles.vx = angles.vy = 0;
    angles.vz = effect->roll;
    RotMatrix(&angles, &world);
    g_MagicRockScale.vx = g_MagicRockScale.vy = g_MagicRockScale.vz = 0x1000;
    ScaleMatrix(&world, &g_MagicRockScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicRock.color = 0x80 - effect->frame * 8;
    g_MagicRock.model = g_MagicRockModels[effect->type];
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRock, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy -= 400;
        effect->roll += 0x100;
        effect->frame++;
        if (effect->frame == DEBRIS_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// A pebble, a flat picture, that rises and fades.
void MagicDrawPebble(void) {
    MagicBreathEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicPebble.frameIndex = effect->type;
    g_MagicPebble.color.r = g_MagicPebble.color.g = g_MagicPebble.color.b = 0x80 - effect->frame * 8;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPebble, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy -= 300;
        effect->frame++;
        if (effect->frame == DEBRIS_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The blast, a dome over a ring on the ground, spreads. Rocks, pebbles and explosions rise from its edge.
void MagicDrawBlast(void) {
    MATRIX view;
    MATRIX world;
    MagicBreathEffect* child;
    s16 radius;
    s16 angle;
    s16 i;
    MagicBreathEffect* effect = CURRENT_EFFECT;

    g_MagicBlastAngles.vx = 0;
    g_MagicBlastAngles.vy = effect->frame << 6;
    g_MagicBlastAngles.vz = 0;
    RotMatrixYXZ(&g_MagicBlastAngles, &world);
    g_MagicBlastScale.vx = g_MagicBlastScale.vy = g_MagicBlastScale.vz = effect->frame * 2000;
    ScaleMatrix(&world, &g_MagicBlastScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicBlast.color = 0x80 - effect->frame * 6;
    g_MagicBlast.model = g_MagicBlastDome;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    RotMatrix(&g_MagicBlastAngles, &world);
    g_MagicBlastScale.vx = g_MagicBlastScale.vy = g_MagicBlastScale.vz = effect->frame * 800;
    ScaleMatrix(&world, &g_MagicBlastScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = 0;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicBlast.color = 0x80 - effect->frame * 6;
    g_MagicBlast.model = g_MagicBlastRing;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        radius = effect->frame * 240;
        // Only one pebble: the loop places the same one twice.
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPebble)];
        for (i = 0; i < 2; i++) {
            angle = rand() % 0x1000;
            child->pos.vx = (rcos(angle) * radius) >> 12;
            child->pos.vz = (rsin(angle) * radius) >> 12;
            child->pos.vy = 0;
            child->type = rand() % 7;
        }
        if (!(effect->frame & 1)) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRock)];
            angle = rand() % 0x1000;
            child->pos.vx = (rcos(angle) * radius) >> 12;
            child->pos.vz = (rsin(angle) * radius) >> 12;
            child->pos.vy = 0;
            child->type = rand() % 4;
            child->roll = rand() % 0x1000;
        }
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpactExact)];
            angle = rand() % 0x1000;
            child->pos.vx = (rcos(angle) * radius) >> 12;
            child->pos.vz = (rsin(angle) * radius) >> 12;
            child->pos.vy = 0;
        }
        effect->frame++;
        if (effect->frame == BLAST_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Pillars rise at random places, then the ball and the blast follow.
void MagicUpdate(void) {
    MATRIX rotation; // unused, like the two below: for children that fly off in all directions
    SVECTOR angles; // the original reserves this space
    SVECTOR velocity; // the original reserves this space
    MagicBreathEffect* effect = CURRENT_EFFECT;
    MagicBreathEffect* child;
    MagicBreathEffect* pillar;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= 0 && effect->frame < 8) {
        child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawSpark)];
        child->pos.vx = rand() % 6000 - 3000;
        child->pos.vy = 0;
        child->pos.vz = rand() % 6000 - 3000;
        child->type = rand() % 2;
        pillar = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPillar)];
        pillar->pos.vx = child->pos.vx;
        pillar->pos.vy = 0;
        pillar->pos.vz = child->pos.vz;
    }
    if (effect->frame == 20) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBall)];
        child->pos.vx = 0;
        child->pos.vy = -1200;
        child->pos.vz = 0;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlast)];
        child->pos.vx = 0;
        child->pos.vy = -1200;
        child->pos.vz = 0;
        BattlePlaySoundAtActor(0x164, -1, AKAO_PAN_CENTER);
    }
    if (effect->frame == 32) {
        BattleEffectRegister(MagicDrawFlash);
    }
    if (effect->frame == 48) {
        BattleFixedPointRampUpdateInit(0, 16);
    }
    if (effect->frame == 60) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    effect->frame++;
    if (effect->frame == UPDATE_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    MagicBreathEffect* effect;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdate)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleEntityGetCenter(targets, &effect->angles);
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    BattleFixedPointRampUpdateInit(0x1000, 16);
    BattlePlaySoundAtActor(0x173, -1, AKAO_PAN_CENTER);
}
