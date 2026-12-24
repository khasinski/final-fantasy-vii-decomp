//! PSYQ=3.3 CC1=2.6.3
#include "nonoshi.h"

#define FLIGHT_FRAMES 20
#define CLOSE_FRAME 40 // the letters have closed up
#define HIT_FRAME 50
#define PATH_FRAMES 80
#define BLAST_FRAMES 20
#define SHARDS_FRAMES 20
#define FRAMES_PER_LETTER 3

extern void* g_BattlePrim;
extern u8 g_BattleHitActor;
extern SpriteRenderDesc g_MagicSmoke;
extern s32 g_MagicSmokeFrames;
extern SVECTOR g_MagicShardOffsets[SHARD_COUNT];
extern SVECTOR g_MagicShardVelocities[SHARD_COUNT];
extern ModelRenderDesc g_MagicBlast;
extern SVECTOR g_MagicBlastAngles;
extern ModelRenderDesc g_MagicShards;
extern VECTOR g_MagicShardsScale;
extern SVECTOR g_MagicShardsAngles;
extern s16 g_MagicLettersDone;
extern ModelRenderDesc g_MagicLetter;

void MagicDrawBattleImpact(void);

void MagicDrawSmoke(void) {
    MagicCurseEffect* effect = CURRENT_DETACHED;

    BattleSetBillboardMatrix(&effect->pos, 0x1800, 0);
    g_MagicSmoke.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->pos.vy -= 20;
        effect->frame++;
        if (effect->frame >= g_MagicSmokeFrames) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicInitShards(void) {
    s16 i;

    for (i = 0; i < SHARD_COUNT; i++) {
        g_MagicShardOffsets[i].vx = g_MagicShardOffsets[i].vy = g_MagicShardOffsets[i].vz = 0;
        MagicRandomOffset(-150, 50, &g_MagicShardVelocities[i]);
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

void MagicDrawBlast(void) {
    VECTOR scale;
    MATRIX world;
    MATRIX view;
    MagicCurseEffect* effect = CURRENT_EFFECT;

    RotMatrixYXZ(&g_MagicBlastAngles, &world);
    scale.vx = scale.vy = scale.vz = effect->frame * 1600;
    ScaleMatrix(&world, &scale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicBlast.color = 0x80 - effect->frame * 6;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlast, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == BLAST_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawShards(void) {
    MATRIX view;
    MATRIX world;
    MATRIX spin;
    SVECTOR angles;
    MagicCurseEffect* effect = CURRENT_EFFECT;

    RotMatrixYXZ(&g_MagicShardsAngles, &world);
    ScaleMatrix(&world, &g_MagicShardsScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetFarColor(0, 0, 0);
    angles.vx = effect->frame << 9;
    angles.vy = angles.vz = 0;
    RotMatrixYXZ(&angles, &spin);
    g_MagicShards.color = effect->frame * 200;
    g_MagicPrimBuffer = MagicAddScatteredPrims(&g_MagicShards, (ScatterBucket*)g_cDb->ot, 12, g_MagicPrimBuffer,
                                               g_MagicShardOffsets, &view, &spin);
    if (!g_BattlePaused) {
        MagicMoveShards();
        effect->frame++;
        if (effect->frame == SHARDS_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// A letter flies to the target; the letters circle there and close up. When the last one has done so, all break.
void MagicDrawLetter(void) {
    MATRIX view;
    VECTOR scale;
    SVECTOR offset;
    SVECTOR angles;
    MATRIX world;
    MATRIX unused; // the original reserves this space
    MagicCurseEffect* effect = CURRENT_EFFECT;
    MagicCurseEffect* shards;

    offset.vx = rsin(effect->angle) * effect->radius >> 12;
    offset.vz = rcos(effect->angle) * effect->radius >> 12;
    angles.vx = effect->pitch;
    angles.vy = effect->angle;
    angles.vz = 0;
    RotMatrixYXZ(&angles, &world);
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&world, &scale);
    world.t[0] = effect->pos.vx + offset.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz + offset.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetFarColor(0, 0, 0);
    g_MagicLetter.model = g_MagicLetterModels[effect->letter];
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicLetter, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < FLIGHT_FRAMES) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
            effect->scale += 0xC0;
            effect->radius = rsin(effect->frame * 60) * 1000 >> 12;
            effect->pitch += 190;
        }
        if (effect->frame >= FLIGHT_FRAMES && effect->frame <= CLOSE_FRAME) {
            effect->radius -= 30;
        }
        if (effect->frame == CLOSE_FRAME && effect->letter == LETTER_COUNT - 1) {
            shards = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShards)];
            shards->pos.vx = effect->pos.vx;
            shards->pos.vy = effect->pos.vy;
            shards->pos.vz = effect->pos.vz;
            shards->pos.vy += 200;
            g_MagicLettersDone = 1;
        }
        if (g_MagicLettersDone == 1) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->angle += 0x100;
        effect->frame++;
    }
}

void MagicUpdatePath(void) {
    SVECTOR distance; // unused: left over, MagicUpdateAttack in kafun_start.c measures the way to the target in it
    MagicCurseEffect* effect = CURRENT_EFFECT;
    MagicCurseEffect* child;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame < LETTER_COUNT * FRAMES_PER_LETTER && (s16)(effect->frame % FRAMES_PER_LETTER) == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawLetter)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->velocity.vx = (effect->velocity.vx - effect->pos.vx) / FLIGHT_FRAMES;
        child->velocity.vy = (effect->velocity.vy - effect->pos.vy) / FLIGHT_FRAMES;
        child->velocity.vz = (effect->velocity.vz - effect->pos.vz) / FLIGHT_FRAMES;
        child->angle = 0;
        child->radius = 0;
        child->scale = 0x400;
        child->pitch = 0;
        child->letter = effect->frame / FRAMES_PER_LETTER;
        child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawSmoke)];
        child->pos.vx = effect->pos.vx + rand() % 400 - 200;
        child->pos.vy = effect->pos.vy + rand() % 400 - 200;
        child->pos.vz = effect->pos.vz + rand() % 400 - 200;
    }
    if (effect->frame == HIT_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlast)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vy = effect->velocity.vy;
        child->pos.vz = effect->velocity.vz;
    }
    if (effect->frame == HIT_FRAME) {
        BattleQueueTargetImpact(effect->pitch);
    }
    if (effect->frame > CLOSE_FRAME && effect->frame < HIT_FRAME - 2) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawBattleImpact)];
            BattleGetPartPosition(effect->pitch, g_BattleModels[g_BattleHitActor].boneIndices[0], &child->pos);
            child->pos.vx += rand() % 1000 - 500;
            child->pos.vy += rand() % 1000 - 500;
            child->pos.vz += rand() % 1000 - 500;
        }
    }
    effect->frame++;
    if (effect->frame == PATH_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}
