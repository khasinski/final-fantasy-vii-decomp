//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// Shiva's Diamond Dust in its short form: ice gathers around the summon, shoots over the targets
// and is blown apart.
#define SHARD_PARTS 3

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of an icicle: its rotation
    s16 angle;
    s16 variant;
    s16 level;
    s16 distance; // an icicle's
    s16 pad1C;
    s16 caster;
} MagicDiaEffect;

extern MagicDiaEffect g_BattleEffectSlots[];
extern MagicDiaEffect g_BattleDetachedSlots[];
extern u_long g_MagicTexture[];
extern s32 g_MagicWaveModelA[];
extern s32 g_MagicWaveModelB[];
extern s32 g_MagicWaveModelC[];
extern s32 g_MagicConeModelA[];
extern s32 g_MagicConeModelB[];
extern SpriteAnim g_MagicSnow;
extern s16 g_MagicBlowing; // the wave pushes the mist aside
extern ModelRenderDesc g_MagicStar;
extern SVECTOR g_MagicStarAngles;
extern ModelRenderDesc g_MagicHalo;
extern ModelRenderDesc g_MagicRay;
extern SVECTOR g_MagicRayAngles;
extern VECTOR g_MagicIcicleScale;
extern ModelRenderDesc g_MagicIcicle;
extern SVECTOR g_MagicIcicleAngles;
extern SpriteRenderDesc g_MagicMist;
extern SpriteAnim* g_MagicMistFrames[2];
extern VECTOR g_MagicShardScale;
extern ModelRenderDesc g_MagicShard;
extern s32* g_MagicShardModels[2 * SHARD_PARTS];
extern SpriteRenderDesc g_MagicFlake;
extern SVECTOR g_MagicRingAngles;
extern ModelRenderDesc g_MagicRing;
extern ModelRenderDesc g_MagicCone;
extern SVECTOR g_MagicConeAngles;
extern VECTOR g_MagicWaveScale;
extern ModelRenderDesc g_MagicWave;
extern SpriteRenderDesc g_MagicWaveGlow;
extern SVECTOR g_MagicWaveAngles;
extern SVECTOR g_MagicIciclePos;
extern SVECTOR g_MagicPush;
extern s32 g_MagicPushLength;
extern s16 g_MagicTargets;
extern s16 g_MagicCaster;
extern SVECTOR g_MagicSource;
extern SVECTOR g_MagicPushCenter;
extern MATRIX g_MagicDirection; // from the caster to the targets

void MagicSetViewTransform(SVECTOR* pos, SVECTOR* angles, s16 scale, s32 depth);

void MagicDrawStar(void) {
    MagicDiaEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    MagicSetViewTransform(&effect->pos, &g_MagicStarAngles, rsin(effect->frame * 51) * 6, -1000);
    SetFarColor(0, 0, 0);
    g_MagicStar.color = rsin(effect->frame * 51);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicStar, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawHalo(void) {
    MagicDiaEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    BattleSetBillboardMatrix(&effect->pos, (s16)(rsin(effect->frame * 12) * 6), -1000);
    SetFarColor(0, 0, 0);
    g_MagicHalo.color = 0x1000 - ((rsin(effect->frame * 25) << 12) >> 12);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHalo, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 80) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawRay(void) {
    MagicDiaEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    MagicSetViewTransform(&effect->pos, &g_MagicRayAngles, rsin(effect->frame * 68) >> 1, -1000);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRay, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawIcicle(void) {
    MATRIX world;
    MATRIX direction;
    MATRIX view;
    MagicDiaEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    RotMatrixZYX(&effect->velocity, &direction);
    g_MagicIciclePos.vx = 0;
    g_MagicIciclePos.vy = 0;
    g_MagicIciclePos.vz = effect->distance;
    ApplyMatrixSV(&direction, &g_MagicIciclePos, &g_MagicIciclePos);
    g_MagicIciclePos.vx += g_MagicSource.vx;
    g_MagicIciclePos.vy += g_MagicSource.vy;
    g_MagicIciclePos.vz += g_MagicSource.vz;
    RotMatrix(&g_MagicIcicleAngles, &world);
    MulMatrix0(&direction, &world, &world);
    ScaleMatrix(&world, &g_MagicIcicleScale);
    world.t[0] = g_MagicIciclePos.vx;
    world.t[1] = g_MagicIciclePos.vy;
    world.t[2] = g_MagicIciclePos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicIcicle.color = rcos(effect->frame * 68);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicIcicle, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->distance -= 533;
        if (++effect->frame == 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawMist(void) {
    MagicDiaEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    BattleSetBillboardMatrix(&effect->pos, 0x4000, 0);
    g_MagicMist.frames = g_MagicMistFrames[effect->variant];
    g_MagicMist.frameIndex = effect->frame >> 1;
    g_MagicMist.color.r = g_MagicMist.color.g = g_MagicMist.color.b = effect->level * 10;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicMist, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->velocity.vx -= effect->velocity.vx / 8;
        effect->velocity.vy -= effect->velocity.vy / 8;
        effect->velocity.vz -= effect->velocity.vz / 8;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (g_MagicBlowing) {
            if (--effect->level == 0) {
                effect->startFrame = EFFECT_DONE;
                return;
            }
            g_MagicPush.vx = effect->pos.vx - g_MagicPushCenter.vx;
            g_MagicPush.vy = effect->pos.vy - g_MagicPushCenter.vy;
            g_MagicPush.vz = 0;
            g_MagicPushLength = SquareRoot0(g_MagicPush.vx * g_MagicPush.vx + g_MagicPush.vy * g_MagicPush.vy);
            if (g_MagicPushLength == 0) {
                effect->startFrame = EFFECT_DONE;
                return;
            }
            if (g_MagicPushLength < 2000) {
                g_MagicPushLength = (2000 - g_MagicPushLength) / 5;
                VectorNormalSS(&g_MagicPush, &g_MagicPush);
                effect->pos.vx += (g_MagicPush.vx * g_MagicPushLength) >> 12;
                effect->pos.vy += (g_MagicPush.vy * g_MagicPushLength) >> 12;
            }
        }
        if (++effect->frame >= g_MagicMistFrames[effect->variant]->frameCount * 2) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawShard(void) {
    MATRIX world;
    MATRIX view;
    MagicDiaEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s16 i;

    BattleMatrixFromDirection(&effect->velocity, &world);
    g_MagicShardScale.vz = ((rsin(effect->frame << 7) << 12) >> 12) + 0x1000;
    ScaleMatrix(&world, &g_MagicShardScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    for (i = 0; i < SHARD_PARTS; i++) {
        g_MagicShard.model = g_MagicShardModels[effect->variant * SHARD_PARTS + i];
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShard, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == 8 || effect->pos.vy > 0) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawFlake(void) {
    MagicDiaEffect* effect = &g_BattleDetachedSlots[g_BattleDetachedCursor];

    BattleSetBillboardMatrix(&effect->pos, 0x2800, 0);
    g_MagicFlake.frameIndex = effect->frame;
    if (effect->variant) {
        g_MagicFlake.frameIndex |= 0x8000;
        g_MagicFlake.clutBias = 0x40;
    }
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicFlake, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->velocity.vx -= effect->velocity.vx / 8;
        effect->velocity.vy -= effect->velocity.vy / 8;
        effect->velocity.vz -= effect->velocity.vz / 8;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame >= g_MagicSnow.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawRing(void) {
    MATRIX world;
    MATRIX view;
    VECTOR scale;
    MagicDiaEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    if (effect->frame >= 3) {
        RotMatrixYXZ(&g_MagicRingAngles, &world);
        MulMatrix0(&g_MagicDirection, &world, &world);
        scale.vx = scale.vy = scale.vz = 0x6000 - effect->frame * 600;
        ScaleMatrix(&world, &scale);
        world.t[0] = effect->pos.vx;
        world.t[1] = effect->pos.vy;
        world.t[2] = effect->pos.vz;
        CompMatrix(&g_BattleWorldView.m, &world, &view);
        SetRotMatrix(&view);
        SetTransMatrix(&view);
        SetFarColor(0, 0, 0);
        g_MagicRing.color = rsin(effect->frame * 51);
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        if (++effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawCone(void) {
    MATRIX world;
    MATRIX view;
    VECTOR scale;
    MagicDiaEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    RotMatrixYXZ(&g_MagicConeAngles, &world);
    MulMatrix0(&g_MagicDirection, &world, &world);
    scale.vx = scale.vz = 0x6000 - effect->frame * 450;
    scale.vy = (effect->frame < 7 ? effect->frame : 6) * 1800;
    ScaleMatrix(&world, &scale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicCone.color = (u32)rsin(effect->frame * 51) >> 1;
    g_MagicCone.model = g_MagicConeModelA;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCone, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicCone.model = g_MagicConeModelB;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCone, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The wave that leaves the summon, with a ring behind it every frame.
void MagicDrawWave(void) {
    MATRIX world;
    MATRIX view;
    SVECTOR unused; // the original reserves this space
    MagicDiaEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicDiaEffect* child;

    RotMatrixYXZ(&g_MagicWaveAngles, &world);
    MulMatrix0(&g_MagicDirection, &world, &world);
    ScaleMatrix(&world, &g_MagicWaveScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicWave.color = (u32)rcos(effect->frame * 51) >> 5;
    g_MagicWave.model = g_MagicWaveModelA;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWave, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicWave.model = g_MagicWaveModelB;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWave, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicWave.model = g_MagicWaveModelC;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWave, g_cDb->ot, 12, g_MagicPrimBuffer);
    BattleSetBillboardMatrix(&effect->pos, 0x4000, 0);
    g_MagicWaveGlow.color.r = g_MagicWaveGlow.color.g = g_MagicWaveGlow.color.b = rsin(effect->frame * 51) >> 5;
    g_MagicWaveGlow.frameIndex = effect->frame % 2;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicWaveGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        if (++effect->frame == 6) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicFlashScreen(void) {
    MagicDiaEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s16 level = (rsin(effect->frame * 68) * 255) >> 12;

    g_BattlePrim = BattleAddScreenFlash(level, level, level);
    if (!g_BattlePaused) {
        if (++effect->frame == 30) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateDia(void) {
    SVECTOR offset;
    SVECTOR angles;
    MATRIX rotation;
    MagicDiaEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicDiaEffect* child;
    s16 angle;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHalo)];
        child->pos.vx = g_MagicSource.vx;
        child->pos.vy = g_MagicSource.vy;
        child->pos.vz = g_MagicSource.vz;
        g_AkaoCmd.opcode = AKAO_PLAY_SLOT2;
        g_AkaoCmd.params[0] = BattlePositionToStereoPan(&g_BattleModels[g_MagicCaster].rootTrans);
        g_AkaoCmd.params[1] = 0x2A8;
        AkaoExec();
    }
    if (effect->frame >= 0 && effect->frame < 20) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRay)];
        child->pos.vx = g_MagicSource.vx;
        child->pos.vy = g_MagicSource.vy;
        child->pos.vz = g_MagicSource.vz;
        offset.vx = 0;
        offset.vy = 0;
        offset.vz = 4000;
        angles.vx = rand() % 1600 - 800;
        angles.vy = rand() % 1600 - 800;
        angles.vz = 0;
        RotMatrix(&angles, &rotation);
        ApplyMatrixSV(&rotation, &offset, &offset);
        child->pos.vx += offset.vx;
        child->pos.vy += offset.vy;
        child->pos.vz += offset.vz;
        child->velocity.vx = -offset.vx / 15;
        child->velocity.vy = -offset.vy / 15;
        child->velocity.vz = -offset.vz / 15;
    }
    if (effect->frame >= 10 && effect->frame < 25) {
        for (i = 0; i < 4; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawIcicle)];
            child->velocity.vx = rand() % 1600 - 800;
            child->velocity.vy = 0;
            child->velocity.vz = rand() % 4096;
            child->distance = 8000;
        }
    }
    if (effect->frame >= 60 && effect->frame < 75 && effect->frame % 5 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStar)];
        child->pos.vx = g_MagicSource.vx;
        child->pos.vy = g_MagicSource.vy;
        child->pos.vz = g_MagicSource.vz;
    }
    if (effect->frame == 30) {
        g_AkaoCmd.opcode = AKAO_PLAY_SLOT1;
        g_AkaoCmd.params[0] = BattlePositionToStereoPan(&g_BattleModels[g_MagicCaster].rootTrans);
        g_AkaoCmd.params[1] = 0x12E;
        AkaoExec();
    }
    if (effect->frame >= 30 && effect->frame < 60) {
        for (i = 0; i < 4; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShard)];
            angle = rand() % 4096;
            child->pos.vx = g_MagicSource.vx + ((rcos(angle) * 600) >> 12);
            child->pos.vy = g_MagicSource.vy + ((rsin(angle) * 600) >> 12);
            child->pos.vz = g_MagicSource.vz;
            offset.vx = effect->pos.vx + ((rcos(angle) * 2000) >> 12);
            offset.vy = 0;
            offset.vz = effect->pos.vz - ((rsin(angle) * 2000) >> 12);
            offset.vx -= child->pos.vx;
            offset.vy -= child->pos.vy;
            offset.vz -= child->pos.vz;
            VectorNormalSS(&offset, &offset);
            child->velocity.vx = (offset.vx * 1000) >> 12;
            child->velocity.vy = (offset.vy * 1000) >> 12;
            child->velocity.vz = (offset.vz * 1000) >> 12;
            child->variant = rand() % 2;
            child->angle = angle;
        }
    }
    if (effect->frame >= 35 && effect->frame < 50) {
        for (i = 0; i < 3; i++) {
            child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawFlake)];
            angle = rand() % 4096;
            offset.vx = 0;
            offset.vy = -rand() % 1200;
            offset.vz = 0;
            angles.vx = rand() % 2048 - 1024;
            angles.vy = rand() % 4096;
            angles.vz = 0;
            RotMatrixYXZ(&angles, &rotation);
            ApplyMatrixSV(&rotation, &offset, &offset);
            child->pos.vx = effect->pos.vx + offset.vx;
            child->pos.vy = effect->pos.vy + offset.vy;
            child->pos.vz = effect->pos.vz + offset.vz;
            child->velocity.vx = offset.vx / 4;
            child->velocity.vy = offset.vy / 4;
            child->velocity.vz = offset.vz / 4;
            child->variant = rand() % 2;
        }
    }
    if (effect->frame >= 40 && effect->frame < 55) {
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMist)];
            angle = rand() % 4096;
            offset.vx = 0;
            offset.vy = -rand() % 1500;
            offset.vz = 0;
            angles.vx = rand() % 2048 - 1024;
            angles.vy = rand() % 4096;
            angles.vz = 0;
            RotMatrixYXZ(&angles, &rotation);
            ApplyMatrixSV(&rotation, &offset, &offset);
            child->pos.vx = effect->pos.vx + offset.vx;
            child->pos.vy = effect->pos.vy + offset.vy;
            child->pos.vz = effect->pos.vz + offset.vz;
            child->velocity.vx = offset.vx / 4;
            child->velocity.vy = offset.vy / 4;
            child->velocity.vz = offset.vz / 4;
            child->variant = rand() % 2;
            child->level = 12;
        }
    }
    if (effect->frame == 60) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCone)];
        child->pos.vx = g_MagicSource.vx;
        child->pos.vy = g_MagicSource.vy;
        child->pos.vz = g_MagicSource.vz;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWave)];
        child->pos.vx = g_MagicSource.vx;
        child->pos.vy = g_MagicSource.vy;
        child->pos.vz = g_MagicSource.vz;
        offset.vx = 0;
        offset.vy = 0;
        offset.vz = 1200;
        ApplyMatrixSV(&g_MagicDirection, &offset, &child->velocity);
    }
    if (effect->frame == 60) {
        g_MagicBlowing = 1;
        g_MagicPushCenter.vx = effect->pos.vx;
        g_MagicPushCenter.vy = -1000;
        g_MagicPushCenter.vz = effect->pos.vz;
    }
    if (effect->frame == 70) {
        BattleEffectRegister(MagicFlashScreen);
        g_AkaoCmd.opcode = AKAO_PLAY_SLOT2;
        g_AkaoCmd.params[0] = BattlePositionToStereoPan(&g_BattleModels[g_MagicCaster].rootTrans);
        g_AkaoCmd.params[1] = 0x176;
        AkaoExec();
    }
    if (effect->frame == 80) {
        g_AkaoCmd.opcode = AKAO_PLAY_SLOT1;
        g_AkaoCmd.params[0] = 0; // stops the slot
        g_AkaoCmd.params[1] = 0;
        AkaoExec();
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (++effect->frame == 90) {
        BattleFixedPointRampUpdateInit(0, 10);
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    SVECTOR direction;
    MagicDiaEffect* effect;
    u16 height;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicCaster = caster;
    g_MagicTargets = targets;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDia)];
    effect->caster = caster;
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &g_MagicSource);
    BattleEntityGetCenter(targets, &effect->pos);
    direction.vx = effect->pos.vx - g_MagicSource.vx;
    height = g_MagicSource.vy + 800;
    direction.vy = effect->pos.vy - height;
    direction.vz = effect->pos.vz - g_MagicSource.vz;
    BattleMatrixFromDirection(&direction, &g_MagicDirection);
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    BattleFixedPointRampUpdateInit(0xE00, 20);
}
