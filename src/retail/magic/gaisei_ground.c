//! PSYQ=3.3 CC1=2.6.3
#define MAGIC_CAMERA_RECHECK_PAUSE // g_BattlePaused is volatile here too
#include "gaisei.h"

extern SVECTOR g_MagicShardOffsets[SHARD_COUNT];
extern SVECTOR g_MagicShardVelocities[SHARD_COUNT];
extern s16 g_MagicNearestVertices[ACTOR_COUNT];
#ifndef RETAIL_JP
extern VECTOR g_MagicSplashScale;
extern SVECTOR g_MagicSplashAngles;
extern ModelRenderDesc g_MagicSplash;
extern SVECTOR g_MagicPuffAngles;
extern SVECTOR g_MagicPuffOffset;
#endif
extern VECTOR g_MagicGroundScale;
extern SVECTOR g_MagicGroundAngles;
extern ModelRenderDesc g_MagicGround;
extern s16 g_MagicGroundModel[]; // the shape between the two below
extern SVECTOR g_MagicGroundVertices[];
extern SVECTOR g_MagicGroundFrom[];
extern SVECTOR g_MagicGroundTo[];
extern s16 g_MagicFlashLevel;
extern void* g_BattlePrim;
extern SVECTOR g_BattleCameraTarget;
extern RECT g_MagicPageArea;
extern RECT g_MagicPageSource;
extern RECT g_MagicPicture;
extern u16 g_MagicPicturePixels[2];
extern VECTOR g_MagicPagePos;
extern u_long g_MagicTexture[];

#ifdef RETAIL_JP
#define SHARD_SPEED -200
#define PUFF_SPEED -100
#else
#define SHARD_SPEED -300
#define PUFF_SPEED -200
#endif

MATRIX* RotMatrixX(long r, MATRIX* m);
MATRIX* RotMatrixZ(long r, MATRIX* m);
void MagicCopyGround(void* source, void* area);

void MagicInitShards(void) {
    s16 i;

    for (i = 0; i < SHARD_COUNT; i++) {
        g_MagicShardOffsets[i].vx = g_MagicShardOffsets[i].vy = g_MagicShardOffsets[i].vz = 0;
        MagicRandomOffset(SHARD_SPEED, 100, &g_MagicShardVelocities[i]);
    }
}

// The shards fall and bounce off the ground.
void MagicMoveShards(void) {
    s16 i;

    for (i = 0; i < SHARD_COUNT; i++) {
        g_MagicShardOffsets[i].vx += g_MagicShardVelocities[i].vx;
        g_MagicShardOffsets[i].vy += g_MagicShardVelocities[i].vy;
        g_MagicShardOffsets[i].vz += g_MagicShardVelocities[i].vz;
        g_MagicShardVelocities[i].vy += 20;
        if (g_MagicShardOffsets[i].vy > 0) {
            g_MagicShardOffsets[i].vy = 0;
            g_MagicShardVelocities[i].vy = -g_MagicShardVelocities[i].vy;
        }
    }
}

#ifndef RETAIL_JP
void MagicDrawSplash(void) {
    MATRIX world;
    MATRIX unused;
    MATRIX view;
    MagicMeteorEffect* effect = CURRENT_EFFECT;
    MagicMeteorEffect* smoke;
    s16 i;

    RotMatrix(&g_MagicSplashAngles, &world);
    ScaleMatrix(&world, &g_MagicSplashScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    if (effect->frame >= 23) {
        g_MagicSplash.color = (SWELL_FRAMES - effect->frame) * 12;
        g_MagicSplash.flags = 8;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicSplash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 8) {
            for (i = 0; i < 8; i++) {
                smoke = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
                g_MagicPuffOffset.vx = 0;
                g_MagicPuffOffset.vy = -1000;
                g_MagicPuffOffset.vz = 0;
                g_MagicPuffAngles.vx = rand() % 0x400;
                g_MagicPuffAngles.vy = rand() % 0x1000;
                g_MagicPuffAngles.vz = 0;
                RotMatrixYXZ(&g_MagicPuffAngles, &world);
                ApplyMatrixSV(&world, &g_MagicPuffOffset, &g_MagicPuffOffset);
                smoke->pos.vx = effect->pos.vx;
                smoke->pos.vy = effect->pos.vy;
                smoke->pos.vz = effect->pos.vz;
                smoke->pos.vx += g_MagicPuffOffset.vx;
                smoke->pos.vy += g_MagicPuffOffset.vy;
                smoke->pos.vz += g_MagicPuffOffset.vz;
                smoke->velocity.vx = g_MagicPuffOffset.vx / 2;
                smoke->velocity.vy = g_MagicPuffOffset.vy / 2;
                smoke->velocity.vz = g_MagicPuffOffset.vz / 2;
                smoke->type = 1;
            }
        }
        effect->frame++;
        if (effect->frame == SWELL_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
#endif

// The ground swells and lifts the actors, then breaks.
void MagicDrawGround(void) {
    MATRIX world;
    MATRIX spin;
    MATRIX view;
    MagicMeteorEffect* effect = CURRENT_EFFECT;
    MagicMeteorEffect* child;
    SVECTOR* from;
    SVECTOR* to;
    SVECTOR* vertices;
    SVECTOR* a;
    SVECTOR* b;
    SVECTOR* vertex;
    s16 count;
    s16 i;

    RotMatrix(&g_MagicGroundAngles, &world);
    ScaleMatrix(&world, &g_MagicGroundScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    if (effect->frame < SWELL_FRAMES) {
        SetRotMatrix(&view);
        SetTransMatrix(&view);
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicGround, g_cDb->ot, 12, g_MagicPrimBuffer);
    } else {
        g_MagicGround.flags = 0x28;
        g_MagicGround.color = (GROUND_FRAMES - effect->frame) * 0x10;
        RotMatrixYXZ(&g_MagicGroundAngles, &spin);
        RotMatrixX((effect->frame - SWELL_FRAMES) * 400, &spin);
        RotMatrixZ((effect->frame - SWELL_FRAMES) * 200, &spin);
        g_MagicPrimBuffer = MagicAddScatteredPrims(&g_MagicGround, (ScatterBucket*)g_cDb->ot, 12, g_MagicPrimBuffer,
                                                   g_MagicShardOffsets, &view, &spin);
    }
    if (!g_BattlePaused) {
        if (effect->frame < SWELL_FRAMES) {
            from = g_MagicGroundFrom;
            to = g_MagicGroundTo;
            vertices = g_MagicGroundVertices;
            count = g_MagicGroundModel[0] / 8;
            for (i = 0; i < count; i++) {
                a = &from[i];
                b = &to[i];
                vertex = &vertices[i];
                vertex->vx = a->vx + (b->vx - a->vx) * effect->frame / SWELL_FRAMES;
                vertex->vy = a->vy + (b->vy - a->vy) * effect->frame / SWELL_FRAMES;
                vertex->vz = a->vz + (b->vz - a->vz) * effect->frame / SWELL_FRAMES;
            }
            for (i = 0; i < 3; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
                vertex = &vertices[rand() % count];
                child->pos.vx = vertex->vx + g_MagicCenter.vx;
                child->pos.vy = vertex->vy + g_MagicCenter.vy - 400;
                child->pos.vz = vertex->vz + g_MagicCenter.vz;
                child->type = 1;
                child->velocity.vy = PUFF_SPEED;
            }
            for (i = 0; i < ACTOR_COUNT; i++) {
                vertex = &vertices[g_MagicNearestVertices[i]];
                g_BattleModels[i].rootTrans.vy = vertex->vy;
            }
        } else {
            MagicMoveShards();
        }
        if (effect->frame == SWELL_FRAMES) {
            for (i = 0; i < ACTOR_COUNT; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateFall)];
                child->slot = i;
                child->velocity.vy = -40;
            }
            BattlePlaySoundAtActor(0x152, -1, 0x40);
#ifndef RETAIL_JP
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSplash)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
#endif
        }
        effect->frame++;
        if (effect->frame == GROUND_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawFlash(void) {
    MagicMeteorEffect* effect = CURRENT_EFFECT;

    if (g_MagicFlashLevel > 0) {
        g_BattlePrim = BattleAddScreenFlash(g_MagicFlashLevel, g_MagicFlashLevel, g_MagicFlashLevel);
    }
    if (!g_BattlePaused) {
        if (g_MagicFlashLevel > 0) {
            g_MagicFlashLevel -= 0x40;
        }
        g_BattleCameraTarget.vy += 0x20 - (s16)(effect->frame % 2) * 0x40;
        effect->frame++;
        if (effect->frame == SHAKE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The camera shakes less and less while the meteor falls.
void MagicShakeCamera(void) {
    MagicMeteorEffect* effect = CURRENT_EFFECT;
    s32 level;
    s32 side;

    if (!g_BattlePaused) {
        level = 6 - effect->frame;
        side = (1 - (s16)(effect->frame % 2) * 2) * 10;
        g_BattleCameraTarget.vy += level * side;
        effect->frame++;
        if (effect->frame == 6) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdate(void) {
    MATRIX unused;
    MagicMeteorEffect* effect = CURRENT_EFFECT;
    MagicMeteorEffect* child;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 32) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateMeteor)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->velocity.vx = (g_MagicCenter.vx - effect->pos.vx) / FLIGHT_FRAMES;
        child->velocity.vy = (g_MagicCenter.vy - effect->pos.vy) / FLIGHT_FRAMES;
        child->velocity.vz = (g_MagicCenter.vz - effect->pos.vz) / FLIGHT_FRAMES;
        BattlePlaySoundAtActor(0x175, effect->caster, 0x40);
        BattleEffectRegister(MagicShakeCamera);
    }
    if (effect->frame == 42) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlast)];
        child->pos.vx = g_MagicCenter.vx;
        child->pos.vy = g_MagicCenter.vy;
        child->pos.vz = g_MagicCenter.vz;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlow)];
        child->pos.vx = g_MagicCenter.vx;
        child->pos.vy = g_MagicCenter.vy;
        child->pos.vz = g_MagicCenter.vz;
        BattleEffectRegister(MagicDrawFlash);
        BattlePlaySoundAtActor(0xFA, -1, 0x40);
    }
    if (effect->frame == 56) {
        MagicCopyGround(&g_MagicPageSource, &g_MagicPageArea);
    }
    if (effect->frame == 57) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGround)];
        child->pos.vx = g_MagicCenter.vx;
        child->pos.vy = g_MagicCenter.vy;
        child->pos.vz = g_MagicCenter.vz;
        BattlePlaySoundAtActor(0x1AC, -1, 0x40);
    }
    effect->frame++;
    if (effect->frame == UPDATE_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    MagicMeteorEffect* effect;

    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targets;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEnqueueLoadImage(&g_MagicPicture, g_MagicPicturePixels);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdate)];
    effect->caster = caster;
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0], &effect->pos);
    BattleEntityGetCenter(targets, &g_MagicCenter);
    g_MagicCenter.vx = 0;
    g_MagicPagePos.vx = 0;
    g_MagicPagePos.vy = g_MagicCenter.vy;
    g_MagicPagePos.vz = g_MagicCenter.vz;
    MagicFindVertices();
    MagicInitShards();
}
