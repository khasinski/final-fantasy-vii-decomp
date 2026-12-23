//! PSYQ=3.3 CC1=2.6.3
#include "model_prims_scatter.h"
#include "gaisei.h"

// A meteor strikes from the caster among the targets. The ground, with the picture of the real one on it, swells, lifts
// all the actors and bursts into shards, and the actors fall back.

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14[3];
    s16 type;
    s16 slot;
    s16 caster;
} MagicMeteorEffect;

#define SHARD_COUNT 112
#define ACTOR_COUNT 10
#define FLIGHT_FRAMES 10
#define BLAST_FRAMES 15
#define SWELL_FRAMES 30
#define GROUND_FRAMES 50
#define SHAKE_FRAMES 40
#define UPDATE_FRAMES 112
#define TREMOR_FRAMES 6 // while the meteor flies

// Frames of the attack
#define METEOR_FRAME 32
#define IMPACT_FRAME (METEOR_FRAME + FLIGHT_FRAMES)
#define COPY_FRAME 56
#define SWELL_FRAME 57

extern MagicMeteorEffect g_BattleEffectSlots[];
extern s16 g_MagicTargets;
extern SVECTOR g_MagicCenter;
extern SVECTOR g_MagicRestPositions[ACTOR_COUNT];
extern s16 g_MagicNearestVertices[ACTOR_COUNT];
extern s16 g_MagicGroundModel[]; // the shape between the two below

void MagicDrawDebris(void);
void MagicRandomOffset(s32 low, s32 range, SVECTOR* offset);

extern SpriteRenderDesc g_MagicSmoke;
#ifdef RETAIL_JP
typedef struct {
    SpriteAnim* anims[2];
} MagicSmokeAnims;

extern MagicSmokeAnims g_MagicSmokeAnims;
#define SMOKE_ANIMS smoke.anims
#else
extern SpriteAnim* g_MagicSmokeAnims[2];
#define SMOKE_ANIMS g_MagicSmokeAnims
#endif
extern SVECTOR g_MagicBlastAngles;
extern ModelRenderDesc g_MagicBlast;
extern SVECTOR g_MagicGlowAngles;
extern ModelRenderDesc g_MagicGlow;

void MagicDrawSmoke(void) {
#ifdef RETAIL_JP
    MagicSmokeAnims smoke = g_MagicSmokeAnims; // each frame copies the table to the stack
#endif
    MagicMeteorEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicSmoke.frames = SMOKE_ANIMS[effect->type];
    g_MagicSmoke.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
#ifdef RETAIL_JP
        effect->pos.vy += effect->velocity.vy;
#else
        effect->velocity.vx -= effect->velocity.vx / 16;
        effect->velocity.vy -= effect->velocity.vy / 16;
        effect->velocity.vz -= effect->velocity.vz / 16;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
#endif
        effect->frame++;
        if (effect->frame >= SMOKE_ANIMS[effect->type]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The meteor itself isn't drawn, only the smoke and the debris it leaves.
void MagicUpdateMeteor(void) {
    MagicMeteorEffect* effect = CURRENT_EFFECT;
    MagicMeteorEffect* child;
    s16 angle;
#ifdef RETAIL_JP
    s16 i;
#endif

    if (g_BattlePaused) {
        return;
    }
    effect->pos.vx += effect->velocity.vx;
    effect->pos.vy += effect->velocity.vy;
    effect->pos.vz += effect->velocity.vz;
#ifdef RETAIL_JP
    for (i = 0; i < 2; i++) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->velocity.vy = 0;
        child->type = i;
    }
#else
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
    child->pos.vx = effect->pos.vx;
    child->pos.vy = effect->pos.vy;
    child->pos.vz = effect->pos.vz;
    child->velocity.vx = 0;
    child->velocity.vy = 0;
    child->velocity.vz = 0;
    child->type = 0;
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
    child->pos.vx = effect->pos.vx;
    child->pos.vy = effect->pos.vy;
    child->pos.vz = effect->pos.vz;
    child->velocity.vx = 0;
    child->velocity.vy = -50;
    child->velocity.vz = 0;
    child->type = 1;
#endif
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDebris)];
    child->pos.vx = effect->pos.vx;
    child->pos.vz = effect->pos.vz;
    child->pos.vy = 0;
    angle = rand() % 0x1000;
    child->velocity.vx = rcos(angle) * 100 >> 12;
    child->velocity.vz = rsin(angle) * 100 >> 12;
    child->velocity.vy = -rand() % 200 - 100;
    child->type = rand() % 3;
    effect->frame++;
    if (effect->frame == FLIGHT_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawBlast(void) {
    MATRIX world;
    MATRIX view;
    VECTOR scale;
    MagicMeteorEffect* effect = CURRENT_EFFECT;

    RotMatrix(&g_MagicBlastAngles, &world);
    scale.vx = scale.vy = scale.vz = effect->frame * 1000;
    ScaleMatrix(&world, &scale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicBlast.color = effect->frame * 0x100;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == BLAST_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawGlow(void) {
    MATRIX world;
    MATRIX view;
    VECTOR scale;
    MagicMeteorEffect* effect = CURRENT_EFFECT;

    RotMatrix(&g_MagicGlowAngles, &world);
    scale.vx = scale.vy = scale.vz = 0x4000 - effect->frame * 1000;
    ScaleMatrix(&world, &scale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicGlow.color = effect->frame * 0x100;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == BLAST_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// An actor thrown up with the ground falls back to its place.
void MagicUpdateFall(void) {
    MagicMeteorEffect* effect = CURRENT_EFFECT;

    if (!g_BattlePaused) {
        g_BattleModels[effect->slot].rootTrans.vy += effect->velocity.vy;
        effect->velocity.vy += 10;
        if (g_MagicRestPositions[effect->slot].vy <= g_BattleModels[effect->slot].rootTrans.vy) {
            g_BattleModels[effect->slot].rootTrans.vy = g_MagicRestPositions[effect->slot].vy;
            if ((g_MagicTargets >> effect->slot) & 1) {
                BattleQueueTargetImpact(effect->slot);
                BattlePlaySoundAtActor(0x149, effect->slot, AKAO_PAN_CENTER);
            }
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Finds the vertex of the ground under each actor.
void MagicFindVertices(void) {
    VECTOR actor;
    VECTOR vertex;
    VECTOR square;
    s16* model = g_MagicGroundModel;
    s16 count = model[0] / 8;
    SVECTOR* vertices = (SVECTOR*)&model[2];
    SVECTOR* place;
    SVECTOR* rest;
    SVECTOR* ground;
    u32 nearest;
    u32 distance;
    s16 found;
    s16 slot;
    s16 i;

    for (slot = 0; slot < ACTOR_COUNT; slot++) {
        // Both bases are pointers in the loop: the original loads them once, before it.
        SVECTOR* rests = g_MagicRestPositions;
        SVECTOR* trans = &g_BattleModels[0].rootTrans;

        rest = &rests[slot];
        place = (SVECTOR*)((u8*)trans + slot * sizeof(BattleModel));
        rest->vx = place->vx;
        rest->vy = place->vy;
        rest->vz = place->vz;
        actor.vx = place->vx;
        actor.vy = place->vy;
        actor.vz = place->vz;
        nearest = -1;
        found = 0;
        actor.vx -= g_MagicCenter.vx;
        actor.vy = 0;
        actor.vz -= g_MagicCenter.vz;
        for (i = 0; i < count; i++) {
            ground = &vertices[i];
            vertex.vx = ground->vx;
            vertex.vy = ground->vy;
            vertex.vz = ground->vz;
            vertex.vx -= actor.vx;
            vertex.vz -= actor.vz;
            square.vx = vertex.vx * vertex.vx;
            square.vz = vertex.vz * vertex.vz;
            distance = square.vx + square.vz;
            if (distance < nearest) {
                nearest = distance;
                found = i;
            }
        }
        g_MagicNearestVertices[slot] = found;
    }
}

extern SVECTOR g_MagicShardOffsets[SHARD_COUNT];
extern SVECTOR g_MagicShardVelocities[SHARD_COUNT];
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
extern SVECTOR g_MagicGroundVertices[];
extern SVECTOR g_MagicGroundFrom[];
extern SVECTOR g_MagicGroundTo[];
extern s16 g_MagicFlashLevel;
extern RECT g_MagicPageArea;
extern RECT g_MagicPageSource;
extern RECT g_MagicPicture;
extern u16 g_MagicPicturePixels[2];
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
    MATRIX spin; // unused: left over, MagicDrawGround turns the shards by it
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
        g_MagicSplash.flags = MODEL_SEMI_TRANS;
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
        g_MagicGround.flags = MODEL_NO_CULL | MODEL_SEMI_TRANS;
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
            BattlePlaySoundAtActor(0x152, -1, AKAO_PAN_CENTER);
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

// Less and less while the meteor flies.
void MagicShakeCamera(void) {
    MagicMeteorEffect* effect = CURRENT_EFFECT;
    s32 level;
    s32 side;

    if (!g_BattlePaused) {
        level = TREMOR_FRAMES - effect->frame;
        side = (1 - (s16)(effect->frame % 2) * 2) * 10;
        g_BattleCameraTarget.vy += level * side;
        effect->frame++;
        if (effect->frame == TREMOR_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateAttack(void) {
    MATRIX unused; // the original reserves this space
    MagicMeteorEffect* effect = CURRENT_EFFECT;
    MagicMeteorEffect* child;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == METEOR_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateMeteor)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->velocity.vx = (g_MagicCenter.vx - effect->pos.vx) / FLIGHT_FRAMES;
        child->velocity.vy = (g_MagicCenter.vy - effect->pos.vy) / FLIGHT_FRAMES;
        child->velocity.vz = (g_MagicCenter.vz - effect->pos.vz) / FLIGHT_FRAMES;
        BattlePlaySoundAtActor(0x175, effect->caster, AKAO_PAN_CENTER);
        BattleEffectRegister(MagicShakeCamera);
    }
    if (effect->frame == IMPACT_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlast)];
        child->pos.vx = g_MagicCenter.vx;
        child->pos.vy = g_MagicCenter.vy;
        child->pos.vz = g_MagicCenter.vz;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlow)];
        child->pos.vx = g_MagicCenter.vx;
        child->pos.vy = g_MagicCenter.vy;
        child->pos.vz = g_MagicCenter.vz;
        BattleEffectRegister(MagicDrawFlash);
        BattlePlaySoundAtActor(0xFA, -1, AKAO_PAN_CENTER);
    }
    if (effect->frame == COPY_FRAME) {
        MagicCopyGround(&g_MagicPageSource, &g_MagicPageArea);
    }
    if (effect->frame == SWELL_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGround)];
        child->pos.vx = g_MagicCenter.vx;
        child->pos.vy = g_MagicCenter.vy;
        child->pos.vz = g_MagicCenter.vz;
        BattlePlaySoundAtActor(0x1AC, -1, AKAO_PAN_CENTER);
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
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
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
