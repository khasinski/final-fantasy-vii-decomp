//! PSYQ=3.3 CC1=2.6.3
#include "jaki.h"

#define PARTICLE_COUNT 150
#define SPAWN_FRAMES 15 // also the frame of the hit
#define PARTICLE_FLIGHT 5 // frames

typedef struct {
    s16 startFrame; // of a particle: its picture
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    MATRIX* matrix;
    s16 size;
    s16 pad1A;
} MagicParticle;

// Scratchpad work areas
typedef struct {
    MATRIX matrix;
    VECTOR scale;
} MagicStreakWork;

#define STREAK_WORK ((MagicStreakWork*)0x1F800000)

typedef struct {
    SVECTOR vector; // rotation, then velocity
    MATRIX matrix;
} MagicSpawnWork;

#define SPAWN_WORK ((MagicSpawnWork*)0x1F800000)

extern void (*g_MagicParticleTasks[PARTICLE_COUNT])(MagicParticle*);
extern MagicParticle g_MagicParticles[PARTICLE_COUNT];
extern SpriteRenderDesc g_MagicSpark;
extern SpriteRenderDesc g_MagicStreak;
extern s32 g_MagicNextMatrix;
extern MATRIX g_MagicStreakTurn;
extern MATRIX g_MagicMatrices[PARTICLE_COUNT];

void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);
void BattleMatrixOrthonormalize(MATRIX* matrix);

void MagicClearParticles(void) {
    s32 i;

    for (i = PARTICLE_COUNT - 1; i >= 0; i--) {
        g_MagicParticleTasks[i] = NULL;
    }
}

MagicParticle* MagicAddParticle(void (*task)(MagicParticle*)) {
    s32 i;

    for (i = 0; i < PARTICLE_COUNT; i++) {
        if (g_MagicParticleTasks[i] == NULL) {
            g_MagicParticleTasks[i] = task;
            g_MagicParticles[i].startFrame = 0;
            g_MagicParticles[i].frame = 0;
            return &g_MagicParticles[i];
        }
    }
    return NULL;
}

void MagicUpdateParticles(void) {
    MagicJakiEffect* effect = CURRENT_EFFECT;
    s32 count;
    s32 i;

    count = 0;
    for (i = 0; i < PARTICLE_COUNT; i++) {
        if (g_MagicParticleTasks[i] != NULL) {
            g_MagicParticleTasks[i](&g_MagicParticles[i]);
            if (g_MagicParticles[i].startFrame == EFFECT_DONE) {
                g_MagicParticleTasks[i] = NULL;
            } else {
                count++;
            }
        }
    }
    if (count == 0 && g_BattleEffectCount < 2) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawSpark(MagicParticle* spark) {
    s32 frame;

    frame = spark->frame;
    if (frame < 2) {
        g_MagicSpark.color.r = g_MagicSpark.color.g = g_MagicSpark.color.b = frame << 6;
    } else if ((frame -= 2) < 3) {
        g_MagicSpark.color.r = g_MagicSpark.color.g = g_MagicSpark.color.b = -(frame << 7) / 2 + 0x80;
    } else {
        spark->startFrame = EFFECT_DONE;
        return;
    }
    BattleSetBillboardMatrix(&spark->pos, spark->size, 0);
    g_MagicSpark.frameIndex = spark->startFrame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    spark->frame++;
    spark->pos.vx += spark->velocity.vx;
    spark->pos.vy += spark->velocity.vy;
    spark->pos.vz += spark->velocity.vz;
}

void MagicDrawStreak(MagicParticle* streak) {
    MATRIX* matrix = &STREAK_WORK->matrix;
    VECTOR* scale = &STREAK_WORK->scale;
    s32 frame;

    frame = streak->frame;
    if (frame < 2) {
        g_MagicStreak.color.r = g_MagicStreak.color.g = g_MagicStreak.color.b = frame << 6;
    } else if ((frame -= 2) < 3) {
        g_MagicStreak.color.r = g_MagicStreak.color.g = g_MagicStreak.color.b = -(frame << 7) / 3 + 0x80;
    } else {
        streak->startFrame = EFFECT_DONE;
        return;
    }
    streak->matrix->t[0] = streak->pos.vx;
    streak->matrix->t[1] = streak->pos.vy;
    streak->matrix->t[2] = streak->pos.vz;
    CompMatrix(&g_BattleWorldView.m, streak->matrix, matrix);
    BattleMatrixOrthonormalize(matrix);
    scale->vx = scale->vy = scale->vz = streak->size;
    ScaleMatrix(matrix, scale);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicStreak, g_cDb->ot, 12, g_MagicPrimBuffer);
    streak->frame++;
    streak->pos.vx += streak->velocity.vx;
    streak->pos.vy += streak->velocity.vy;
    streak->pos.vz += streak->velocity.vz;
}

// Puts a particle at a random place around the target and lets it fly inwards.
#define PLACE_PARTICLE(particle)                                                                                       \
    vector->vx = 0;                                                                                                    \
    vector->vy = rand() & 0xFFF;                                                                                       \
    vector->vz = -(rand() & 0x7FF);                                                                                    \
    RotMatrixYXZ(vector, matrix);                                                                                      \
    vector->vx = rand() % 500 + 500;                                                                                   \
    vector->vy = 0;                                                                                                    \
    vector->vz = 0;                                                                                                    \
    ApplyMatrixSV(matrix, vector, vector);                                                                             \
    particle->pos.vx = effect->pos.vx + vector->vx * PARTICLE_FLIGHT;                                                  \
    particle->pos.vy = effect->pos.vy + vector->vy * PARTICLE_FLIGHT;                                                  \
    particle->pos.vz = effect->pos.vz + vector->vz * PARTICLE_FLIGHT;                                                  \
    particle->velocity.vx = -vector->vx;                                                                               \
    particle->velocity.vy = -vector->vy;                                                                               \
    particle->velocity.vz = -vector->vz;                                                                               \
    particle->size = rand() % 4096 + 0x1000;                                                                           \
    particle->startFrame = rand() % 3

// Sparks and streaks fly in towards the target from all sides.
void MagicSpawnParticles(void) {
    MagicJakiEffect* effect = CURRENT_EFFECT;
    MagicParticle* particle;
    SVECTOR* vector = &SPAWN_WORK->vector;
    MATRIX* matrix = &SPAWN_WORK->matrix;
    s32 i;

    for (i = 0; i < g_MagicSparkCount; i++) {
        particle = MagicAddParticle(MagicDrawSpark);
        PLACE_PARTICLE(particle);
    }
    for (i = 0; i < g_MagicStreakCount; i++) {
        particle = MagicAddParticle(MagicDrawStreak);
        PLACE_PARTICLE(particle);
        BattleMatrixFromDirection(vector, matrix);
        MulMatrix0(matrix, &g_MagicStreakTurn, &g_MagicMatrices[g_MagicNextMatrix]);
        particle->matrix = &g_MagicMatrices[g_MagicNextMatrix];
        g_MagicNextMatrix = (g_MagicNextMatrix + 1) % PARTICLE_COUNT;
    }
    if (++effect->frame >= SPAWN_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicUpdateTarget(void) {
    MagicJakiEffect* effect = CURRENT_EFFECT;
    MagicJakiEffect* spawner;

    if (effect->frame == 0) {
        spawner = &g_BattleEffectSlots[BattleEffectRegister(MagicSpawnParticles)];
        spawner->pos = effect->pos;
    }
    if (effect->frame == SPAWN_FRAMES) {
        BattleQueueTargetImpact(effect->startFrame);
    }
    if (effect->frame == ATTACK_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
