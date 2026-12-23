//! PSYQ=3.3 CC1=2.6.3
#include "beat.h"

// The value on the way from one to the other, after some of the frames.
#define LERP(from, to, frame, frames) ((from) + ((to) - (from)) * (frame) / (frames))

#define FADE_IN 15
#define SHINE 25
#define FADE_OUT 15

typedef struct {
    MATRIX matrix;
    SVECTOR rotation;
    VECTOR scale;
} MagicSparkWork;

typedef struct {
    SVECTOR vector;
    MATRIX matrix;
} MagicDustWork;

extern u8 g_MagicDustFrameCount;
extern SpriteAnim g_MagicSmokeA;
extern SpriteAnim g_MagicSmokeB;
extern ModelRenderDesc g_MagicRing;
extern SpriteRenderDesc g_MagicSpark;
extern MagicSparkWork* g_MagicSparkWork;
extern SpriteRenderDesc g_MagicDust;
extern SpriteRenderDesc g_MagicSmoke;
extern MagicDustWork* g_MagicDustWork;

void BattleSetMatrixPosition(SVECTOR* pos, s16 depth, MATRIX* m);

void MagicDrawRing(void) {
    MagicLightEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < FADE_IN) {
        if (frame == 0) {
            BattleFixedPointRampUpdateInit(0x800, FADE_IN);
        }
        g_MagicRing.color = LERP(0x1000, 0x800, frame, FADE_IN);
    } else if ((frame -= FADE_IN) < SHINE) {
        g_MagicRing.color = 0x800;
    } else if ((frame -= SHINE) < FADE_OUT) {
        if (frame == 0) {
            BattleFixedPointRampUpdateInit(0, FADE_OUT);
        }
        g_MagicRing.color = LERP(0x800, 0x1000, frame, FADE_OUT);
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    BattleSetBillboardMatrix(&effect->pos, 0x800, effect->depth);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawSpark(void) {
    MagicLightEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 size;

    if (frame < 5) {
        g_MagicSpark.color.r = g_MagicSpark.color.g = g_MagicSpark.color.b = LERP(0, 0x80, frame, 5);
        size = effect->size;
    } else if ((frame -= 5) < 20) {
        *(s32*)&g_MagicSpark.color = 0x2E808080;
        size = effect->size;
    } else if ((frame -= 20) < 5) {
        g_MagicSpark.color.r = g_MagicSpark.color.g = g_MagicSpark.color.b = LERP(0x80, 0, frame, 5);
        size = LERP(effect->size, 0, frame, 5);
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicSparkWork->rotation.vx = 0;
    g_MagicSparkWork->rotation.vy = 0;
    g_MagicSparkWork->rotation.vz = effect->u.turn.roll;
    RotMatrixYXZ(&g_MagicSparkWork->rotation, &g_MagicSparkWork->matrix);
    g_MagicSparkWork->scale.vx = g_MagicSparkWork->scale.vy = g_MagicSparkWork->scale.vz = size;
    ScaleMatrix(&g_MagicSparkWork->matrix, &g_MagicSparkWork->scale);
    BattleSetMatrixPosition(&effect->pos, effect->depth, &g_MagicSparkWork->matrix);
    SetRotMatrix(&g_MagicSparkWork->matrix);
    SetTransMatrix(&g_MagicSparkWork->matrix);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 25) {
            effect->pos.vy += 75;
            effect->u.turn.roll += 0x80;
        }
        effect->frame++;
    }
}

void MagicSpawnSparks(void) {
    MagicLightEffect* effect = CURRENT_EFFECT;
    MagicLightEffect* spark;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 1; i++) {
        spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
        spark->startFrame = 10 - effect->frame;
        BattleGetPartPosition(effect->startFrame, rand() % g_BattleModels[effect->startFrame].numBones, &spark->pos);
        spark->pos.vx += rand() % 200 - 100;
        spark->pos.vy += rand() % 200 - 1975;
        spark->pos.vz += rand() % 200 - 100;
        spark->u.turn.roll = rand() & 0xFFF;
        spark->size = rand() % 1024 + 0x400;
        spark->depth = effect->depth;
    }
    if (++effect->frame >= 10) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawDust(void) {
    MagicLightEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x1000, -0x100);
    g_MagicDust.frameIndex = effect->frame / 2;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicDust, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame / 2 >= g_MagicDustFrameCount) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        effect->pos.vx += effect->u.velocity.vx;
        effect->pos.vy += effect->u.velocity.vy;
        effect->pos.vz += effect->u.velocity.vz;
        effect->u.velocity.vx = effect->u.velocity.vx * 3 >> 2;
        effect->u.velocity.vy = (effect->u.velocity.vy * 7 >> 3) + 30;
        effect->u.velocity.vz = effect->u.velocity.vz * 3 >> 2;
    }
}

void MagicDrawSmoke(void) {
    MagicLightEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->size, effect->depth);
    g_MagicSmoke.frames = effect->startFrame == 0 ? &g_MagicSmokeA : &g_MagicSmokeB;
    g_MagicSmoke.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= (u8)g_MagicSmoke.frames->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Smoke spirals up around the target.
void MagicUpdateSpiral(void) {
    MagicLightEffect* effect = CURRENT_EFFECT;
    MagicLightEffect* smoke;

    if (g_BattlePaused) {
        return;
    }
    smoke = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
    smoke->startFrame = effect->frame & 1;
    smoke->pos.vx = effect->pos.vx + ((rsin(effect->u.turn.angle) * effect->depth) >> 12);
    smoke->pos.vy = effect->pos.vy + rand() % 100 - 50;
    smoke->pos.vz = effect->pos.vz + ((rcos(effect->u.turn.angle) * effect->depth) >> 12);
    smoke->size = rand() % 4096 + 0x1000;
    smoke->depth = -(smoke->size * 16) >> 9;
    effect->pos.vy -= 40;
    effect->u.turn.angle += 0x280;
    if (++effect->frame >= 20) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicUpdateLight(void) {
    MagicLightEffect* effect = CURRENT_EFFECT;
    MagicLightEffect* child;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 56) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = 0;
        child->pos.vz = effect->pos.vz;
        child->depth = effect->depth;
    }
    if (effect->frame == 56) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicSpawnSparks)];
        child->startFrame = effect->startFrame;
        child->depth = effect->depth;
    }
    if (effect->frame == 97) {
        for (i = 0; i < 20; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
            child->pos = effect->pos;
            g_MagicDustWork->vector.vx = 0;
            g_MagicDustWork->vector.vy = rand() & 0xFFF;
            g_MagicDustWork->vector.vz = -(rand() % 256 + 0x200);
            RotMatrixYXZ(&g_MagicDustWork->vector, &g_MagicDustWork->matrix);
            g_MagicDustWork->vector.vx = rand() % 200 + 300;
            g_MagicDustWork->vector.vy = 0;
            g_MagicDustWork->vector.vz = 0;
            ApplyMatrixSV(&g_MagicDustWork->matrix, &g_MagicDustWork->vector, &child->u.velocity);
        }
        BattleQueueTargetImpact(effect->startFrame);
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnLight(s32 target, s32 caster) {
    MagicLightEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateLight)];

    effect->startFrame = target;
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    effect->depth = -g_BattleModels[target].collisionRadius;
}

void MagicUpdateSounds(void) {
    MagicLightEffect* effect = CURRENT_EFFECT;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 5) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x15);
    } else if (effect->frame == 56) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x11E);
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
