//! PSYQ=3.3 CC1=2.6.3
#include "tail.h"

#ifdef RETAIL_JP
#define RING_RADIUS 600
#else
#define RING_RADIUS radius
#endif

extern SpriteRenderDesc g_MagicSpike;
extern ModelRenderDesc g_MagicBeam;
extern VECTOR g_MagicBeamScale;
extern SVECTOR g_MagicBeamAngles;
extern ModelRenderDesc g_MagicRing;
extern VECTOR g_MagicRingScale;
#ifndef RETAIL_JP
extern SVECTOR g_MagicRingAngles;
#endif
extern SpriteRenderDesc g_MagicMuzzle;
extern s32 g_MagicMuzzleFrames;
extern ModelRenderDesc g_MagicMuzzleGlow;
extern SVECTOR g_MagicOrigin;
extern s16 g_MagicTargets;
extern u_long g_MagicTexture[];

void MagicDrawSpike(void) {
    MATRIX rotation;
    MATRIX transform;
    SVECTOR angles;
    s32 flag;
    s16 i;
    MagicTailEffect* effect = CURRENT_DETACHED;

    for (i = 0; i < 3; i++) {
        transform.m[0][i] = transform.m[1][i] = transform.m[2][i] = 0;
    }
    angles.vz = effect->roll + 0x400;
    angles.vx = 0;
    angles.vy = effect->type;
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->pos, (VECTOR*)transform.t, &flag);
    transform.m[0][0] = transform.m[1][1] = transform.m[2][2] = 0x6000;
    MulMatrix(&transform, &g_BattleWorldView.m);
    RotMatrixYXZ(&angles, &rotation);
    MulMatrix(&transform, &rotation);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    g_MagicSpike.color.r = g_MagicSpike.color.g = g_MagicSpike.color.b = 0x80 - effect->frame * 16;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSpike, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->frame++;
        if (effect->frame == SPIKE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The beam from the caster to the point it sweeps.
void MagicDrawBeam(void) {
    MATRIX direction;
    MATRIX world;
    MATRIX view;
    SVECTOR offset;
    s16 distance;
    MagicTailEffect* effect = CURRENT_EFFECT;

    RotMatrixYXZ(&g_MagicBeamAngles, &world);
    offset.vx = effect->velocity.vx - g_MagicOrigin.vx;
    offset.vy = effect->velocity.vy - g_MagicOrigin.vy;
    offset.vz = effect->velocity.vz - g_MagicOrigin.vz;
    distance = SquareRoot0(offset.vx * offset.vx + offset.vy * offset.vy + offset.vz * offset.vz);
    BattleMatrixFromDirection(&offset, &direction);
    MulMatrix0(&direction, &world, &world);
    g_MagicBeamScale.vy = (distance << 12) / BEAM_LENGTH;
    ScaleMatrix(&world, &g_MagicBeamScale);
    world.t[0] = g_MagicOrigin.vx;
    world.t[1] = g_MagicOrigin.vy;
    world.t[2] = g_MagicOrigin.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicBeam.color = effect->frame * 0x1000 / BEAM_FRAMES;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeam, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == BEAM_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawRing(void) {
#ifdef RETAIL_JP
    SVECTOR angles;
#endif
    MATRIX view;
    MATRIX world;
    MagicTailEffect* effect = CURRENT_EFFECT;

#ifdef RETAIL_JP
    angles.vx = 0;
    angles.vy = effect->frame << 6;
    angles.vz = 0;
    RotMatrixYXZ(&angles, &world);
    g_MagicRingScale.vx = g_MagicRingScale.vz = (effect->frame << 8) + 0x3000;
    g_MagicRingScale.vy = (effect->frame << 8) + 0x2000;
#else
    RotMatrixYXZ(&g_MagicRingAngles, &world);
    g_MagicRingScale.vx = g_MagicRingScale.vz = ((rsin(effect->frame * 34) * 0x2000) >> 12) + 0x2000;
#endif
    ScaleMatrix(&world, &g_MagicRingScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
#ifdef RETAIL_JP
    g_MagicRing.color = 0x80 - effect->frame * 4;
#else
    g_MagicRing.color = (rcos(effect->frame * 34) * 0x80) >> 12;
#endif
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == RING_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateHit(void) {
    MATRIX rotation;
    SVECTOR angles;
    SVECTOR velocity;
#ifdef RETAIL_JP
    s32 flag;
#endif
    MagicTailEffect* child;
    s16 angle;
#ifndef RETAIL_JP
    s16 radius;
#endif
    s16 i;
    MagicTailEffect* effect = CURRENT_EFFECT;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        for (i = 0; i < SPIKE_COUNT; i++) {
            child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawSpike)];
            child->pos.vx = effect->velocity.vx;
            child->pos.vy = 0;
            child->pos.vz = effect->velocity.vz;
            child->roll = angle = -rand() % 0x400;
            velocity.vx = (rcos(angle) * 160) >> 12;
            velocity.vy = (rsin(angle) * 160) >> 12;
            velocity.vz = 0;
            angles.vx = angles.vz = 0;
            child->type = angles.vy = i * 0x1000 / 16;
            RotMatrixYXZ(&angles, &rotation);
#ifdef RETAIL_JP
            rotation.t[0] = rotation.t[1] = rotation.t[2] = 0;
            SetRotMatrix(&rotation);
            SetTransMatrix(&rotation);
            RotTransSV(&velocity, &child->velocity, &flag);
#else
            ApplyMatrixSV(&rotation, &velocity, &child->velocity);
#endif
        }
    }
    if (effect->frame < 12 && !(effect->frame % 4)) {
        i = effect->frame >> 2;
#ifndef RETAIL_JP
        radius = g_BattleModels[effect->target].collisionRadius;
#endif
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->pos.vx = effect->velocity.vx + ((rsin(i * 0x555) * RING_RADIUS) >> 12);
        child->pos.vy = 0;
        child->pos.vz = effect->velocity.vz + ((rcos(i * 0x555) * RING_RADIUS) >> 12);
    }
    if (effect->frame < 6) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
            child->pos.vx = effect->velocity.vx + rand() % 1600 - 800;
            child->pos.vy = -rand() % 500;
            child->pos.vz = effect->velocity.vz + rand() % 1600 - 800;
        }
    }
    if (effect->frame >= 19 && effect->frame < 30) {
        child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawSequence)];
        child->pos.vx = effect->velocity.vx + rand() % 1200 - 600;
        child->pos.vy = effect->velocity.vy + -rand() % 500 - 200;
        child->pos.vz = effect->velocity.vz + rand() % 1200 - 600;
        child->type = rand() % 2 + 2;
        child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawSequence)];
        child->pos.vx = effect->velocity.vx + rand() % 1200 - 600;
        child->pos.vy = effect->velocity.vy + -rand() % 500 - 200;
        child->pos.vz = effect->velocity.vz + rand() % 1200 - 600;
        child->type = rand() % 2;
    }
    if (effect->frame == 20) {
        BattleQueueTargetImpact(effect->target);
    }
    effect->frame++;
    if (effect->frame == RING_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicUpdateSweep(void) {
    SVECTOR pos;
    MagicTailEffect* child;
    s16 angle;
    s16 i;
    s32 distance;
    AkaoCmd* command;
    MagicTailEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&g_MagicOrigin, 0x3000, 0);
    g_MagicMuzzle.frameIndex = effect->frame % g_MagicMuzzleFrames;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicMuzzle, g_cDb->ot, 12, g_MagicPrimBuffer);
    BattleSetBillboardMatrix(&g_MagicOrigin, 0x1000, 0);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicMuzzleGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeam)];
        child->velocity.vx = effect->pos.vx;
        child->velocity.vz = effect->pos.vz;
        child->velocity.vy = 0;
        child->type = effect->frame % 2 + 3;
        effect->pos.vx += effect->velocity.vx;
        if (!(effect->frame & 1)) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDebris)];
            child->pos.vx = effect->pos.vx;
            child->pos.vz = effect->pos.vz;
            child->pos.vy = 0;
            angle = rand() % 0x1000;
            child->velocity.vx = (rcos(angle) * 100) >> 12;
            child->velocity.vz = (rsin(angle) * 100) >> 12;
            child->velocity.vy = -rand() % 200 - 100;
            child->type = rand() % 16 + 4;
        }
        child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawSequence)];
        child->pos.vx = effect->pos.vx + rand() % 200 - 100;
        child->pos.vz = effect->pos.vz + rand() % 200 - 100;
        child->pos.vy = 0;
        child->type = 5;
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &pos);
                distance = pos.vx - effect->pos.vx;
                if (distance < 0) {
                    distance = -distance;
                }
                if (distance < 600) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateHit)];
                    BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->velocity);
                    child->target = i;
                    command = &g_AkaoCmd;
                    command->opcode = 0x29;
                    command->params[0] = 0x40;
                    command->params[1] = 0x176;
                    g_MagicTargets ^= 1 << i;
                    AkaoExec();
                }
            }
        }
        effect->frame++;
        if (effect->frame == SWEEP_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdate(void) {
    MATRIX rotation; // unused, like the two below: for children that fly off in all directions
    SVECTOR angles;
    SVECTOR velocity;
    MagicTailEffect* effect = CURRENT_EFFECT;
    MagicTailEffect* sweep;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        sweep = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSweep)];
        sweep->pos.vx = effect->pos.vx + 0x1000;
        sweep->pos.vy = 0;
        sweep->pos.vz = effect->pos.vz;
        sweep->velocity.vx = -0x222;
        sweep->velocity.vy = sweep->velocity.vz = 0;
        g_AkaoCmd.opcode = 0x28;
        g_AkaoCmd.params[0] = 0x40;
        g_AkaoCmd.params[1] = 0x173;
        AkaoExec();
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        BattleFixedPointRampUpdateInit(0xC00, 10);
    }
    effect->frame++;
    if (effect->frame == UPDATE_FRAMES) {
        effect->startFrame = EFFECT_DONE;
        BattleFixedPointRampUpdateInit(0, 10);
    }
}

void MagicStart(s32 targets, s32 caster) {
    MagicTailEffect* effect;

    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targets;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdate)];
    effect->caster = caster;
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[15], &g_MagicOrigin);
    BattleEntityGetCenter(targets, &effect->pos);
}
