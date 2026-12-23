//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define PARTICLE_COUNT 200

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 rise;
    s16 riseSpeed;
    s16 riseGrowth;
    s16 swing;
    s16 pad1C;
    s16 lifetime;
} MagicFlameParticle;

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad4[14];
} MagicRollEffect;

typedef struct {
    SVECTOR pos;
    SVECTOR direction;
    VECTOR result;
    MATRIX matrix;
    s32 flag;
} MagicRollScratch;

extern MagicRollEffect g_BattleEffectSlots[];
extern s16 g_BattleEffectCount;
extern SpriteRenderDesc g_MagicFlame;
extern SVECTOR* g_MagicFlamePos;
extern SVECTOR g_MagicNozzles[4];
extern MagicRollScratch* g_MagicScratch;
extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern MagicFlameParticle g_MagicParticles[PARTICLE_COUNT];
extern u_long g_MagicTexture[];

void BattleComputeRelativeMatrix(MATRIX* parent, MATRIX* child, MATRIX* out);

void MagicDrawParticle(MagicFlameParticle* particle) {
    s32 distance = rsin(particle->swing * particle->frame / 20);

    g_MagicFlamePos->vy = particle->pos.vy + ((particle->velocity.vy * distance) >> 12) + particle->rise;
    if (g_MagicFlamePos->vy > 0) {
        g_MagicFlamePos->vy = -rand() % 100;
    }
    g_MagicFlamePos->vx = particle->pos.vx + ((particle->velocity.vx * distance) >> 12);
    g_MagicFlamePos->vz = particle->pos.vz + ((particle->velocity.vz * distance) >> 12);
    g_MagicFlame.frameIndex = particle->frame * 10 / particle->lifetime;
    BattleSetBillboardMatrix(g_MagicFlamePos, 0x1800, -0x180);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlame, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++particle->frame >= particle->lifetime) {
            particle->startFrame = EFFECT_DONE;
        } else {
            particle->rise += particle->riseSpeed;
            particle->riseSpeed += particle->riseGrowth;
        }
    }
}

void MagicDrawParticles(void) {
    MagicRollEffect* effect = CURRENT_EFFECT;
    s32 count = 0;
    s32 i;

    for (i = 0; i < PARTICLE_COUNT; i++) {
        if (g_MagicParticles[i].startFrame != EFFECT_DONE) {
            MagicDrawParticle(&g_MagicParticles[i]);
            count++;
        }
    }
    if (count == 0 && g_BattleEffectCount < 3) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicClearParticles(void) {
    s32 i;

    for (i = 0; i < PARTICLE_COUNT; i++) {
        g_MagicParticles[i].startFrame = EFFECT_DONE;
    }
}

MagicFlameParticle* MagicAddParticle(void) {
    s32 i;

    for (i = 0; i < PARTICLE_COUNT; i++) {
        if (g_MagicParticles[i].startFrame == EFFECT_DONE) {
            g_MagicParticles[i].startFrame = 0;
            g_MagicParticles[i].frame = 0;
            return &g_MagicParticles[i];
        }
    }
    return 0;
}

// The reach of the flames goes up and down over six frames.
void MagicSpawnFlames(SVECTOR* pos, SVECTOR* direction, s32 frame, s32 count) {
    MagicFlameParticle* particle;
    s32 speed;
    s32 reach;
    s32 spread;
    s32 i;

    for (i = 0; i < count; i++) {
        particle = MagicAddParticle();
        particle->lifetime = rand() % 15 + 10;
        spread = 50;
        particle->pos.vx = pos->vx - spread + rand() % 100;
        particle->pos.vy = pos->vy - spread + rand() % 100;
        particle->pos.vz = pos->vz - spread + rand() % 100;
        reach = 0xE00;
        speed = ((rsin((frame << 12) / 6) << 10) >> 12) + (rand() % 1024 + reach);
        particle->velocity.vx = (direction->vx * speed) >> 12;
        particle->velocity.vy = (direction->vy * speed) >> 12;
        particle->velocity.vz = (direction->vz * speed) >> 12;
        particle->rise = 0;
        particle->riseSpeed = 75;
        particle->riseGrowth = -(rand() % 5 + 5);
        particle->swing = rand() % 128 + 0x400;
    }
}

void MagicUpdateRoll(void) {
    MagicRollEffect* effect = CURRENT_EFFECT;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        MagicClearParticles();
        BattleEffectRegister(MagicDrawParticles);
        if (effect->frame == 0) {
            BattleAkaoCommand(0x20, 0x40, 0x88);
        }
    }
    if (effect->frame >= 0 && effect->frame < 58) {
        BattleComputeRelativeMatrix(&g_BattleWorldView.m, &g_BattleModels[g_MagicCaster].boneTransforms[2].m, &g_MagicScratch->matrix);
        SetRotMatrix(&g_MagicScratch->matrix);
        SetTransMatrix(&g_MagicScratch->matrix);
        for (i = 0; i < 4; i++) {
            RotTrans(&g_MagicNozzles[i], &g_MagicScratch->result, &g_MagicScratch->flag);
            g_MagicScratch->pos.vx = g_MagicScratch->result.vx;
            g_MagicScratch->pos.vy = g_MagicScratch->result.vy;
            g_MagicScratch->pos.vz = g_MagicScratch->result.vz;
            g_MagicScratch->direction.vx = g_MagicNozzles[i].vx << 3;
            g_MagicScratch->direction.vy = g_MagicNozzles[i].vy << 3;
            g_MagicScratch->direction.vz = 2400;
            ApplyRotMatrix(&g_MagicScratch->direction, &g_MagicScratch->result);
            g_MagicScratch->direction.vx = g_MagicScratch->result.vx;
            g_MagicScratch->direction.vy = g_MagicScratch->result.vy;
            g_MagicScratch->direction.vz = g_MagicScratch->result.vz;
            MagicSpawnFlames(&g_MagicScratch->pos, &g_MagicScratch->direction, effect->frame, 2);
        }
    }
    if (effect->frame == 50) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame == 78) {
        BattleAkaoCommand(0x20, 0x40, 0);
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
