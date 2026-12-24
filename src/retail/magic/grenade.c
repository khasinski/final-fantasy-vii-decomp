//! PSYQ=3.3 CC1=2.6.3
#include "grenade.h"

typedef struct {
    MATRIX matrix;
    VECTOR scale;
} MagicDomeWork;

typedef struct {
    SVECTOR angles;
    MATRIX matrix;
    VECTOR scale;
} MagicSplinterWork;

// Part of the engine's display state of a unit; battle_private.h cannot be included here.
typedef struct {
    u8 pad0[0x33];
    u8 animSpeed;
    u8 pad34[0x40];
} MagicActorState;

#define ANIM_SPEED_STOPPED 3
#define DOME_WORK ((MagicDomeWork*)0x1F800000)
#define SPLINTER_WORK ((MagicSplinterWork*)0x1F800000)
#define SMOKE_POS ((SVECTOR*)0x1F800000)
#define DOME_FRAMES 20
#define SPLINTER_FRAMES 10
#define SPLINTER_FADE_FRAMES 5
#define SPLINTERS_PER_FRAME 7
#define SPLINTERS_FRAMES 6
#define SMOKE_PER_FRAME 4
#define SMOKE_FRAMES 15
#define FLASH_FRAMES 10

// Frames of the attack
#define BANG_FRAME 40
#define FIRE_FRAME 43
#define HIT_FRAME 65

// Primitive codes of a splinter, solid and half transparent
#define FT4_CODE 0x2C
#define FT4_SEMI_CODE 0x2E

extern MagicActorState g_BattleActorStates[];
extern ModelRenderDesc g_MagicFire;
extern ModelRenderDesc g_MagicFireShade;
extern ModelRenderDesc g_MagicCore;
extern VECTOR g_MagicCoreScale;
extern ModelRenderDesc g_MagicScorch;
extern MATRIX g_MagicScorchMatrix;
extern SpriteRenderDesc g_MagicSplinter;
extern SpriteRenderDesc g_MagicSmoke;
extern u8 g_MagicSmokeFrames[];
extern ModelRenderDesc g_MagicFlash;
extern MATRIX g_MagicFlashMatrix;
extern s32 g_MagicDomeScale;

s32 BattlePositionToStereoPan(SVECTOR* pos);

void MagicDrawDome(void) {
    MagicGrenadeEffect* effect = CURRENT_EFFECT;
    MATRIX* matrix = &DOME_WORK->matrix;
    VECTOR* scale = &DOME_WORK->scale;
    s32 frame;

    frame = effect->frame;
    if (frame < DOME_FRAMES / 2) {
        g_MagicFire.color = g_MagicFireShade.color = g_MagicCore.color = 0;
    } else if ((frame -= DOME_FRAMES / 2) < DOME_FRAMES / 2) {
        g_MagicFire.color = g_MagicFireShade.color = g_MagicCore.color =
            (frame << 12) / (DOME_FRAMES / 2);
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    RotMatrix(&effect->velocity, matrix);
    matrix->t[0] = effect->pos.vx;
    matrix->t[1] = effect->pos.vy;
    matrix->t[2] = effect->pos.vz;
    g_MagicDomeScale = scale->vx = scale->vy = scale->vz =
        (effect->frame << 9) / DOME_FRAMES;
    ScaleMatrix(matrix, scale);
    CompMatrix(&g_BattleWorldView.m, matrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicFire, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicFireShade, g_cDb->ot, 12, g_MagicPrimBuffer);
    ScaleMatrix(matrix, &g_MagicCoreScale);
    SetRotMatrix(matrix);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCore, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->velocity.vy -= 0x40;
    }
}

void MagicDrawScorch(void) {
    MagicGrenadeEffect* effect = CURRENT_EFFECT;
    MATRIX* matrix = &DOME_WORK->matrix;
    s32 frame;

    frame = effect->frame;
    if (frame < DOME_FRAMES / 2) {
        g_MagicScorch.color = 0x800;
    } else if ((frame -= DOME_FRAMES / 2) < DOME_FRAMES / 2) {
        g_MagicScorch.color = (frame << 11) / (DOME_FRAMES / 2) + 0x800;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicScorchMatrix.m[0][0] = g_MagicScorchMatrix.m[1][1] = g_MagicScorchMatrix.m[2][2] =
        (effect->frame << 10) / DOME_FRAMES;
    g_MagicScorchMatrix.t[0] = effect->pos.vx;
    g_MagicScorchMatrix.t[1] = effect->pos.vy;
    g_MagicScorchMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicScorchMatrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicScorch, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawSplinter(void) {
    MagicGrenadeEffect* effect = CURRENT_EFFECT;
    SVECTOR* angles = &SPLINTER_WORK->angles;
    MATRIX* matrix = &SPLINTER_WORK->matrix;
    VECTOR* scale = &SPLINTER_WORK->scale;
    s32 frame;

    frame = effect->frame;
    if (frame < SPLINTER_FRAMES) {
        *(s32*)&g_MagicSplinter.color = FT4_CODE << 24 | 0x808080;
    } else if ((frame -= SPLINTER_FRAMES) < SPLINTER_FADE_FRAMES) {
        g_MagicSplinter.color.cd = FT4_SEMI_CODE;
        g_MagicSplinter.color.r = g_MagicSplinter.color.g = g_MagicSplinter.color.b =
            -(frame << 7) / SPLINTER_FADE_FRAMES - 0x80;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    angles->vx = effect->angleX * 16;
    angles->vy = effect->angleY * 16;
    angles->vz = effect->angleZ * 16;
    RotMatrixYXZ(angles, matrix);
    matrix->t[0] = effect->pos.vx;
    matrix->t[1] = effect->pos.vy;
    matrix->t[2] = effect->pos.vz;
    scale->vx = scale->vy = scale->vz = effect->scale;
    ScaleMatrix(matrix, scale);
    CompMatrix(&g_BattleWorldView.m, matrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_MagicSplinter.frameIndex = effect->startFrame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSplinter, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx = (effect->velocity.vx * 15) >> 4;
        effect->velocity.vy = ((effect->velocity.vy * 15) >> 4) + 50;
        effect->velocity.vz = (effect->velocity.vz * 15) >> 4;
        effect->angleX += effect->spinX;
        effect->angleY += effect->spinY;
        effect->angleZ += effect->spinZ;
    }
}

void MagicThrowSplinters(void) {
    MagicGrenadeEffect* effect = CURRENT_EFFECT;
    SVECTOR* angles;
    MATRIX* matrix;
    MagicGrenadeEffect* child;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    angles = &SPLINTER_WORK->angles;
    matrix = &SPLINTER_WORK->matrix;
    for (i = 0; i < SPLINTERS_PER_FRAME; i++) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSplinter)];
        child->pos = effect->pos;
        angles->vx = 0;
        angles->vy = rand() & 0xFFF;
        angles->vz = rand() % 0x600 - 0x300;
        RotMatrixYXZ(angles, matrix);
        angles->vx = 0;
        angles->vy = -(rand() % 500 + 500);
        angles->vz = 0;
        ApplyMatrixSV(matrix, angles, &child->velocity);
        child->angleX = child->angleY = child->angleZ = 0;
        child->spinX = rand() - 0x80;
        child->spinY = rand() - 0x80;
        child->spinZ = rand() - 0x80;
        child->scale = rand() % 0x1000 + 0x1000;
        child->startFrame = rand() % 3;
    }
    if (++effect->frame >= SPLINTERS_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawSmoke(void) {
    MagicGrenadeEffect* effect = CURRENT_EFFECT;

    SMOKE_POS->vx = effect->pos.vx + ((effect->velocity.vx * g_MagicDomeScale) >> 12);
    SMOKE_POS->vy = effect->pos.vy;
    SMOKE_POS->vz = effect->pos.vz + ((effect->velocity.vz * g_MagicDomeScale) >> 12);
    BattleSetBillboardMatrix(SMOKE_POS, effect->scale, 0);
    g_MagicSmoke.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= g_MagicSmokeFrames[0]) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicBlowSmoke(void) {
    MagicGrenadeEffect* effect = CURRENT_EFFECT;
    MagicGrenadeEffect* child;
    s32 angle;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < SMOKE_PER_FRAME; i++) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
        child->pos = effect->pos;
        angle = rand() & 0xFFF;
        child->velocity.vx = (u32)(rsin(angle) * 0x465) >> 8;
        child->velocity.vy = 0;
        child->velocity.vz = (u32)(rcos(angle) * 0x465) >> 8;
        child->scale = rand() % 0x800 + 0x1000;
    }
    if (++effect->frame >= SMOKE_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawFlash(void) {
    MagicGrenadeEffect* effect = CURRENT_EFFECT;

    g_MagicFlash.color = (effect->frame << 12) / FLASH_FRAMES;
    g_MagicFlashMatrix.m[0][0] = g_MagicFlashMatrix.m[1][1] = g_MagicFlashMatrix.m[2][2] = (effect->frame << 13) / FLASH_FRAMES;
    g_MagicFlashMatrix.t[0] = effect->pos.vx;
    g_MagicFlashMatrix.t[1] = effect->pos.vy;
    g_MagicFlashMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicFlashMatrix, &DOME_WORK->matrix);
    SetRotMatrix(&DOME_WORK->matrix);
    SetTransMatrix(&DOME_WORK->matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicFlash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= FLASH_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateAttack(void) {
    MagicGrenadeEffect* effect = CURRENT_EFFECT;
    MagicGrenadeEffect* child;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == BANG_FRAME) {
        BattleFixedPointRampInit(1);
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0xFA);
    }
    if (effect->frame == BANG_FRAME + 1) {
        BattleFixedPointRampReconfigure(3);
    }
    if (effect->frame == BANG_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
        child->pos = effect->pos;
    }
    if (effect->frame == FIRE_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDome)];
        child->pos = effect->pos;
        child->velocity.vx = 0;
        child->velocity.vy = 0;
        child->velocity.vz = 0;
    }
    if (effect->frame == FIRE_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawScorch)];
        child->pos = effect->pos;
    }
    if (effect->frame == FIRE_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicThrowSplinters)];
        child->pos = effect->pos;
    }
    if (effect->frame == FIRE_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicBlowSmoke)];
        child->pos = effect->pos;
    }
    if (effect->frame == HIT_FRAME) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
                g_BattleActorStates[i].animSpeed = ANIM_SPEED_STOPPED;
            }
        }
    }
    if (effect->frame == HIT_FRAME) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
