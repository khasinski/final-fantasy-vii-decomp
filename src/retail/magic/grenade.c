//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// The grenade goes off: a flash, a dome of fire that swells and spins, splinters and smoke.
typedef struct {
    s16 startFrame; // of a splinter: its picture
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the dome: its angles
    u8 angleX;        // of a splinter
    u8 angleY;
    u8 angleZ;
    u8 pad17;
    s8 spinX;
    s8 spinY;
    s8 spinZ;
    u8 pad1B;
    s16 scale;
    s16 pad1E;
} MagicGrenadeEffect;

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
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define DOME_WORK ((MagicDomeWork*)0x1F800000)
#define SPLINTER_WORK ((MagicSplinterWork*)0x1F800000)
#define DOME_FRAMES 20

extern MagicGrenadeEffect g_BattleEffectSlots[];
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
extern s32 g_MagicTargets;
extern u_long g_MagicTexture[];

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
    if (frame < 10) {
        *(s32*)&g_MagicSplinter.color = 0x2C808080;
    } else if ((frame -= 10) < 5) {
        g_MagicSplinter.color.cd = 0x2E;
        g_MagicSplinter.color.r = g_MagicSplinter.color.g = g_MagicSplinter.color.b =
            -(frame << 7) / 5 - 0x80;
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
    for (i = 0; i < 7; i++) {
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
    if (++effect->frame >= 6) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawSmoke(void) {
    MagicGrenadeEffect* effect = CURRENT_EFFECT;

    SPLINTER_WORK->angles.vx = effect->pos.vx + ((effect->velocity.vx * g_MagicDomeScale) >> 12);
    SPLINTER_WORK->angles.vy = effect->pos.vy;
    SPLINTER_WORK->angles.vz = effect->pos.vz + ((effect->velocity.vz * g_MagicDomeScale) >> 12);
    BattleSetBillboardMatrix(&SPLINTER_WORK->angles, effect->scale, 0);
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
    for (i = 0; i < 4; i++) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
        child->pos = effect->pos;
        angle = rand() & 0xFFF;
        child->velocity.vx = (u32)(rsin(angle) * 0x465) >> 8;
        child->velocity.vy = 0;
        child->velocity.vz = (u32)(rcos(angle) * 0x465) >> 8;
        child->scale = rand() % 0x800 + 0x1000;
    }
    if (++effect->frame >= 15) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawFlash(void) {
    MagicGrenadeEffect* effect = CURRENT_EFFECT;

    g_MagicFlash.color = (effect->frame << 12) / 10;
    g_MagicFlashMatrix.m[0][0] = g_MagicFlashMatrix.m[1][1] = g_MagicFlashMatrix.m[2][2] = (effect->frame << 13) / 10;
    g_MagicFlashMatrix.t[0] = effect->pos.vx;
    g_MagicFlashMatrix.t[1] = effect->pos.vy;
    g_MagicFlashMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicFlashMatrix, &DOME_WORK->matrix);
    SetRotMatrix(&DOME_WORK->matrix);
    SetTransMatrix(&DOME_WORK->matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicFlash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdate(void) {
    MagicGrenadeEffect* effect = CURRENT_EFFECT;
    MagicGrenadeEffect* child;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 40) {
        BattleFixedPointRampInit(1);
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0xFA);
    }
    if (effect->frame == 41) {
        BattleFixedPointRampReconfigure(3);
    }
    if (effect->frame == 40) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
        child->pos = effect->pos;
    }
    if (effect->frame == 43) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDome)];
        child->pos = effect->pos;
        child->velocity.vx = 0;
        child->velocity.vy = 0;
        child->velocity.vz = 0;
    }
    if (effect->frame == 43) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawScorch)];
        child->pos = effect->pos;
    }
    if (effect->frame == 43) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicThrowSplinters)];
        child->pos = effect->pos;
    }
    if (effect->frame == 43) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicBlowSmoke)];
        child->pos = effect->pos;
    }
    if (effect->frame == 65) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
                g_BattleActorStates[i].animSpeed = ANIM_SPEED_STOPPED;
            }
        }
    }
    if (effect->frame == 65) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
