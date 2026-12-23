//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 size;
    s16 pad0E[3];
    s16 target;
    s16 pad16[5];
} TifaBlowSequence;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 velX;
    s16 velY;
    s16 velZ;
    s16 accelY;
    s16 scale;
    s16 pad16;
    s16 rotX;
    s16 rotXVel;
    s16 duration;
    s16 fadeStart;
} TifaBlowDolphin;

// One of the two parts of the splash
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 scale;
    s16 scaleVel;
    s16 scaleY;
    s16 scaleYVel;
    s16 pad14[2];
    s16 duration;
    s16 fadeStart;
    s16 pad1C[2];
} TifaBlowSplash;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C;
    s16 velY;
    s16 pad10;
    s16 accelY;
    s16 scale;
    s16 pad16[3];
    s16 duration;
    s16 delay;
} TifaBlowPuff;

typedef union {
    TifaBlowSequence sequence;
    TifaBlowDolphin dolphin;
    TifaBlowSplash splash;
    TifaBlowPuff puff;
} TifaBlowEffect;

// Everything is as large as Tifa, within limits.
#define DOLPHIN_MIN_SIZE 0x100
#define DOLPHIN_MAX_SIZE 1600
#define SPRAY_MAX_SIZE 1266

#define DOLPHIN_POSES 13
#define FLASH_COUNT 6

extern TifaBlowEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicRiseSpark;
extern s32 g_MagicSplashColumnModel[];
extern s32 g_MagicSplashCrownModel[];
extern u8* g_MagicDolphinFrames[DOLPHIN_POSES]; // the vertices of each pose
extern s32 g_MagicDolphinModel[];
extern s32 g_MagicFlashFrames[FLASH_COUNT];
extern s32 g_MagicFlashHeights[FLASH_COUNT];

void* MagicDrawG3Model(TifaDrawCtx* ctx, s32 depthCue);

// A puff that shoots up from the ground, slows down and fades out.
void MagicDrawRiseSpark(void) {
    TifaBlowPuff* effect = &CURRENT_EFFECT->puff;
    CVECTOR* color;
    s32 shade;

    if (effect->frame < effect->delay) {
        if (!g_BattlePaused) {
            effect->frame++;
        }
        return;
    }
    if (effect->frame >= 2) {
        shade = -0x80 - ((effect->frame - 2) << 4);
    } else {
        shade = 0x80;
    }
    color = &g_MagicRiseSpark.color;
    color->b = shade;
    color->g = shade;
    color->r = shade;
    BattleSetBillboardMatrix(&effect->pos, effect->scale, -(effect->scale >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicRiseSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vy += effect->velY;
        effect->velY += effect->accelY;
        if (effect->velY > 0) {
            effect->velY >>= 1;
        }
        effect->accelY += effect->accelY >> 5;
        effect->frame++;
    }
}

// The water that the dolphin throws up when it leaps out of the ground: a tall funnel.
void MagicDrawSplashColumn(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    TifaBlowSplash* effect = &CURRENT_EFFECT->splash;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    PLACE_MODEL(rot, mat, scale, effect->pos, effect->scale);
    SET_MODEL_DESC(g_MagicSplashColumnModel, MODEL_SEMI_TRANS, 0x80, BLEND_ADD, 0);
    if (effect->frame >= effect->fadeStart) {
        SCRATCH_MODEL->color = 0x80 - FADE_PROGRESS(effect, 0x80);
    }
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->scale += effect->scaleVel;
        effect->scaleVel -= effect->scaleVel >> 3;
        effect->frame++;
    }
}

// The low crown around it, which gets wider and flatter.
void MagicDrawSplashCrown(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    TifaBlowSplash* effect = &CURRENT_EFFECT->splash;

    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &mat);
    mat.t[0] = effect->pos.vx;
    mat.t[1] = effect->pos.vy;
    mat.t[2] = effect->pos.vz;
    scale.vx = scale.vz = effect->scale;
    scale.vy = effect->scaleY;
    ScaleMatrix(&mat, &scale);
    CompMatrix(&g_BattleWorldView.m, &mat, &mat);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);
    SET_MODEL_DESC(g_MagicSplashCrownModel, MODEL_SEMI_TRANS, 0x80, BLEND_ADD, 0);
    if (effect->frame >= effect->fadeStart) {
        SCRATCH_MODEL->color = 0x80 - FADE_PROGRESS(effect, 0x80);
    }
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->scale += effect->scaleVel;
        effect->scaleVel -= effect->scaleVel >> 3;
        effect->scaleY += effect->scaleYVel;
        effect->frame++;
    }
}

// The dolphin of Dolphin Blow: it leaps up, bends and dives from the eighth frame on.
void MagicDrawDolphin(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    TifaBlowDolphin* effect = &CURRENT_EFFECT->dolphin;
    TifaDrawCtx* ctx;
    s32 frameIdx;
    s32 cue;

    rot.vx = effect->rotX;
    rot.vy = g_BattleModels[g_MagicCaster].rootRot.vy + 0x800;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &mat);
    mat.t[0] = effect->pos.vx;
    mat.t[1] = effect->pos.vy;
    mat.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&mat, &scale);
    CompMatrix(&g_BattleWorldView.m, &mat, &mat);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);
    frameIdx = effect->frame;
    if (frameIdx >= DOLPHIN_POSES) {
        frameIdx = DOLPHIN_POSES - 1;
    }
    ctx = TIFA_CTX;
    ctx->vertices = g_MagicDolphinFrames[frameIdx];
    ctx->model = g_MagicDolphinModel;
    ctx->ot = g_cDb->ot;
    ctx->otShift = 12;
    ctx->prim = g_MagicPrimBuffer;
    if (effect->frame >= effect->fadeStart) {
        cue = FADE_PROGRESS(effect, 0x1000);
    } else {
        cue = 0;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = MagicDrawG3Model(ctx, cue);
    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velX;
        effect->pos.vy += effect->velY;
        effect->pos.vz += effect->velZ;
        effect->velY += effect->accelY;
        if (effect->velY > 0) {
            effect->velY >>= 2;
        }
        effect->accelY += effect->accelY / 14;
        if (effect->frame >= 8) {
            effect->rotX += effect->rotXVel;
            effect->rotXVel += 5;
        }
        effect->frame++;
    }
}

// Dolphin Blow: the dolphin leaps out of the ground behind Tifa, puffs rise around it and flashes mark the hit.
// Every spawn works out its distance behind Tifa again; with one shared value the registers differ.
void MagicTifaDolphinBlow(void) {
    TifaBlowEffect* effect;
    TifaBlowEffect* spawned;
    s32 size;
    s32 dist;
    s32 radius;
    s32 height;
    s32 speed;
    s32 accel;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    BattleGetPartPosition(g_MagicCaster, TIFA_BODY, &g_MagicCasterPos);
    if (effect->sequence.frame == 10) {
        size = g_BattleModels[g_MagicCaster].collisionRadius + 50;
        i = g_BattleModels[g_MagicCaster].rootRot.vy;
        if (size > DOLPHIN_MAX_SIZE) {
            size = DOLPHIN_MAX_SIZE;
        }
        if (size < DOLPHIN_MIN_SIZE) {
            size = DOLPHIN_MIN_SIZE;
        }
        effect->sequence.size = size;
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDolphin)];
        dist = -(size * 300 / 256);
        spawned->dolphin.pos.vx = g_MagicCasterPos.vx + ((dist * rsin(i)) >> 12);
        spawned->dolphin.pos.vz = g_MagicCasterPos.vz + ((dist * rcos(i)) >> 12);
        spawned->dolphin.pos.vy -= size * 400 / 256;
        spawned->dolphin.velX = (g_MagicCasterPos.vx - spawned->dolphin.pos.vx) / 20;
        spawned->dolphin.velY = -(size * 480) / 256;
        spawned->dolphin.velZ = (g_MagicCasterPos.vz - spawned->dolphin.pos.vz) / 20;
        spawned->dolphin.accelY = size * 60 / 256;
        spawned->dolphin.scale = size * 16;
        spawned->dolphin.rotX = 0;
        spawned->dolphin.rotXVel = 5;
        spawned->dolphin.duration = 20;
        spawned->dolphin.fadeStart = 14;
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSplashCrown)];
        dist = -(size * 300 / 256);
        spawned->splash.pos.vx = g_MagicCasterPos.vx + ((dist * rsin(i)) >> 12);
        spawned->splash.pos.vy = 0;
        spawned->splash.pos.vz = g_MagicCasterPos.vz + ((dist * rcos(i)) >> 12);
        spawned->splash.scaleY = (size << 12) / 750;
        spawned->splash.scale = spawned->splash.scaleVel = spawned->splash.scaleY / 3;
        spawned->splash.scaleYVel = -(spawned->splash.scaleY / 24);
        spawned->splash.duration = 20;
        spawned->splash.fadeStart = 14;
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSplashColumn)];
        dist = -(size * 300 / 256);
        spawned->splash.pos.vx = g_MagicCasterPos.vx + ((dist * rsin(i)) >> 12);
        spawned->splash.pos.vy = 0;
        spawned->splash.pos.vz = g_MagicCasterPos.vz + ((dist * rcos(i)) >> 12);
        spawned->splash.scale = spawned->splash.scaleVel = (size << 12) / 1350;
        spawned->splash.duration = 20;
        spawned->splash.fadeStart = 14;
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_MagicCasterPos), 0x196);
    }
    if (effect->sequence.frame >= 10 && effect->sequence.frame < 14) {
        size = g_BattleModels[g_MagicCaster].collisionRadius;
        i = g_BattleModels[g_MagicCaster].rootRot.vy;
        if (size > SPRAY_MAX_SIZE) {
            size = SPRAY_MAX_SIZE;
        }
        if (size < DOLPHIN_MIN_SIZE) {
            size = DOLPHIN_MIN_SIZE;
        }
        dist = -(effect->sequence.size * 300 / 256);
        g_MagicBurstPos.vx = g_MagicCasterPos.vx + ((dist * rsin(i)) >> 12);
        g_MagicBurstPos.vz = g_MagicCasterPos.vz + ((dist * rcos(i)) >> 12);
        radius = size * 580 / 256;
        speed = size * 470 / 256;
        accel = size * 58 / 256;
        height = size * 300 / 256;
        for (i = 0; i < 18; i++) {
            spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRiseSpark)];
            spawned->puff.pos.vx = g_MagicBurstPos.vx + rand() % (radius * 2) - radius;
            spawned->puff.pos.vy = -(rand() % height);
            spawned->puff.pos.vz = g_MagicBurstPos.vz + rand() % (radius * 2) - radius;
            spawned->puff.velY = -(speed + rand() % (speed >> 2));
            spawned->puff.accelY = accel + rand() % (accel >> 2);
            dist = rand() % 0x500 + 0x700;
            spawned->puff.scale = (size * (dist << 3)) >> 12;
            spawned->puff.duration = 10;
            spawned->puff.delay = rand() % 4;
        }
    }
    if (effect->sequence.frame >= g_MagicFlashFrames[0] &&
        effect->sequence.frame <= g_MagicFlashFrames[FLASH_COUNT - 1]) {
        BattleGetPartPosition(effect->sequence.target, g_BattleModels[effect->sequence.target].boneIndices[0],
                              &g_MagicBurstPos);
        for (i = 0; i < FLASH_COUNT; i++) {
            if (effect->sequence.frame == g_MagicFlashFrames[i]) {
                spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
                spawned->sequence.pos.vx = g_MagicBurstPos.vx + rand() % 500 - 250;
                spawned->sequence.pos.vy = g_MagicFlashHeights[i];
                spawned->sequence.pos.vz = g_MagicBurstPos.vz + rand() % 500 - 250;
                size = rand() % 0x400 + 0xD00;
                spawned->sequence.size = (size * 0x999) >> 12;
            }
        }
    }
    if (effect->sequence.frame == 10 || effect->sequence.frame == 16) {
        BattleSpawnPartFlickerEffect(g_MagicCaster);
        MagicSpawnFootSparkles(1);
    }
    if (effect->sequence.frame == 11) {
        BattleQueueTargetImpact(effect->sequence.target);
    }
    if (effect->sequence.frame >= 23) {
        effect->sequence.startFrame = EFFECT_DONE;
    }
    effect->sequence.frame++;
}
