//! PSYQ=3.3 CC1=2.6.3
#include "s_guard.h"
#include "effect_prims.h"

#define PARTICLE_COUNT 150

// Frames of MagicUpdateTarget: trails come down around the target one after the other, then shards fly off.
#define TRAIL_START 25
#define TRAIL_STEP 5
#define TRAIL_COUNT 5
#define BURST_FRAME 70

typedef struct {
    s16 life;
    s16 pad2;
    SVECTOR pos;
    s16 size;
    s16 angle;
} MagicParticle;

typedef struct {
    s16 startFrame; // of the whole effect: the target; of a trail: the way it winds; of a shard: when it begins to fade
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 radius;
    s16 angle;
    s16 fall;
    s16 size;
    s16 roll;
    s16 pad1E;
} MagicGuardEffect;

// In the scratchpad
typedef struct {
    MATRIX matrix;
    long flag;
    SVECTOR rotation;
    VECTOR scale;
} MagicParticleWork;

typedef struct {
    SVECTOR vector;
    MATRIX matrix;
    VECTOR scale;
} MagicShardWork;

#define PARTICLE_WORK ((MagicParticleWork*)0x1F800000)
#define SHARD_WORK ((MagicShardWork*)0x1F800000)

extern MagicGuardEffect g_BattleEffectSlots[];
extern MagicParticle g_MagicParticles[PARTICLE_COUNT];
extern SpriteRenderDesc g_MagicParticleSprite;
extern SpriteRenderDesc g_MagicShard;

void MagicDrawParticles(void) {
    MagicGuardEffect* effect = CURRENT_EFFECT;
    MATRIX* matrix = &PARTICLE_WORK->matrix;
    long* flag = &PARTICLE_WORK->flag;
    SVECTOR* rotation = &PARTICLE_WORK->rotation;
    VECTOR* scale = &PARTICLE_WORK->scale;
    MagicParticle* particle;
    s32 count;
    s32 i;

    rotation->vx = rotation->vy = 0;
    particle = g_MagicParticles;
    count = 0;
    for (i = 0; i < PARTICLE_COUNT; i++, particle++) {
        if (particle->life > 0) {
            SetRotMatrix(&g_BattleWorldView.m);
            SetTransMatrix(&g_BattleWorldView.m);
            RotTrans(&particle->pos, (VECTOR*)matrix->t, flag);
            rotation->vz = particle->angle;
            RotMatrixYXZ(rotation, matrix);
            scale->vx = scale->vy = scale->vz =
                ((particle->size << 9) * particle->life) >> 12;
            ScaleMatrix(matrix, scale);
            SetRotMatrix(matrix);
            SetTransMatrix(matrix);
            g_MagicParticleSprite.color.r = g_MagicParticleSprite.color.g = g_MagicParticleSprite.color.b =
                particle->life * 16;
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicParticleSprite, g_cDb->ot, 12, g_MagicPrimBuffer);
            particle->life -= 2;
            count++;
        }
    }
    if (count == 0 && g_BattleEffectCount < 3) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicClearParticles(void) {
    s32 i;

    for (i = PARTICLE_COUNT - 1; i >= 0; i--) {
        g_MagicParticles[i].life = 0;
    }
}

MagicParticle* MagicAddParticle(void) {
    s32 i;

    for (i = 0; i < PARTICLE_COUNT; i++) {
        if (g_MagicParticles[i].life <= 0) {
            return &g_MagicParticles[i];
        }
    }
}

// Winds down around the target, closing in, and leaves particles behind.
void MagicUpdateTrail(void) {
    MagicGuardEffect* effect = CURRENT_EFFECT;
    MagicParticle* particle;
    s32 angle;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 2; i++) {
        angle = effect->angle;
        if (effect->startFrame == 0) {
            angle = -angle;
        }
        particle = MagicAddParticle();
        particle->life = i + 7;
        particle->pos.vx = effect->pos.vx + ((effect->radius * rsin(angle)) >> 12);
        particle->pos.vy = effect->pos.vy;
        particle->pos.vz = effect->pos.vz + ((effect->radius * rcos(angle)) >> 12);
        particle->size = effect->size;
        particle->angle = effect->roll;
        if (effect->radius > 500) {
            effect->radius = (effect->radius * 13) >> 4;
        }
        effect->angle += 136533 / effect->radius;
        effect->pos.vy += effect->fall;
        if (effect->fall > 30) {
            effect->fall = (effect->fall * 7) >> 3;
        }
        effect->roll += 0x100;
    }
    if (++effect->frame >= 20) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawShard(void) {
    MagicGuardEffect* effect = CURRENT_EFFECT;
    SVECTOR* vector = &SHARD_WORK->vector;
    MATRIX* matrix = &SHARD_WORK->matrix;
    VECTOR* scale = &SHARD_WORK->scale;
    s32 frame;

    frame = effect->frame;
    if (frame < effect->startFrame) {
        *(s32*)&g_MagicShard.color = FT4_GREY_TRANS;
    } else if ((frame -= effect->startFrame) < 5) {
        g_MagicShard.color.r = g_MagicShard.color.g = g_MagicShard.color.b = -(frame << 7) / 5 - 0x80;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    BattleSetMatrixPosition(&effect->pos, 0, matrix);
    vector->vx = vector->vy = 0;
    vector->vz = effect->roll;
    RotMatrixYXZ(vector, matrix);
    scale->vx = scale->vy = scale->vz = effect->size;
    ScaleMatrix(matrix, scale);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicShard, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx = (effect->velocity.vx * 7) >> 3;
        effect->velocity.vy = (effect->velocity.vy * 7) >> 3;
        effect->velocity.vz = (effect->velocity.vz * 7) >> 3;
    }
    effect->roll += 0x100;
}

void MagicUpdateTarget(void) {
    MagicGuardEffect* effect = CURRENT_EFFECT;
    MagicGuardEffect* trail;
    MagicGuardEffect* shard;
    SVECTOR* vector;
    MATRIX* matrix;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    vector = &SHARD_WORK->vector;
    matrix = &SHARD_WORK->matrix;
    if (effect->frame == 0) {
        g_BattleStageTint.color.r = 0x80;
        g_BattleStageTint.color.g = 0x60;
        g_BattleStageTint.color.b = 0;
        BattleFixedPointRampUpdateInit(0x800, 10);
    }
    if (effect->frame >= TRAIL_START && effect->frame < TRAIL_START + TRAIL_COUNT * TRAIL_STEP &&
        (effect->frame - TRAIL_START) % TRAIL_STEP == 0) {
        trail = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateTrail)];
        trail->pos.vx = effect->pos.vx;
        trail->pos.vy = -(rand() % 1000 + 4500);
        trail->pos.vz = effect->pos.vz;
        trail->radius = 5000;
        trail->angle = ((effect->frame - TRAIL_START) / TRAIL_STEP << 12) / TRAIL_COUNT;
        trail->fall = 550;
        trail->size = rand() % 4096 + 0x800;
        trail->startFrame = rand() & 1;
        trail->roll = rand() & 0xFFF;
    }
    if (effect->frame == BURST_FRAME) {
        for (i = 0; i < 20; i++) {
            shard = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShard)];
            shard->startFrame = rand() % 5 + 5;
            shard->size = rand() % 4096 + 0x800;
            vector->vx = rand() % 2048 - 0x400;
            vector->vy = rand() & 0xFFF;
            vector->vz = 0;
            RotMatrixYXZ(vector, matrix);
            vector->vx = 0;
            vector->vy = -(rand() % 200 + 300);
            vector->vz = 0;
            ApplyMatrixSV(matrix, vector, &shard->velocity);
            shard->pos = effect->pos;
            shard->roll = rand() & 0xFFF;
        }
    }
    if (effect->frame == BURST_FRAME) {
        BattleQueueTargetImpact(effect->startFrame);
    }
    if (effect->frame == BURST_FRAME) {
        BattleFixedPointRampUpdateInit(0, 10);
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicUpdateSound(void) {
    MagicGuardEffect* effect = CURRENT_EFFECT;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 32) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargets), 0x7D);
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
