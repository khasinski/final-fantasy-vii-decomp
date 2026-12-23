//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"
#include "dethper.h"

// The pieces of a seal fly together around the target, then the finished seal flashes, turns
// and fades out.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angleX;
    s16 spinX;
    s16 angleY;
    s16 spinY;
    s16 angleZ;
    s16 spinZ;
    s16 size;
    s16 glowSize;
    s16 pad1C[2];
} MagicSealEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define SEAL_MODEL ((ModelRenderDesc*)0x1F800000)
#define FLIGHT_FRAMES 12

extern MagicSealEffect g_BattleEffectSlots[];
extern s32 g_MagicGlowModel[];
extern s32 g_MagicSealModel[];
extern s32 g_MagicTarget;
extern s32* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);
void MagicScatterModel(ShatterWork* work);
void* MagicAddScatteredModel(ShatterWork* work, s32 frame);

void MagicDrawGlow(void) {
    MagicSealEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    ModelRenderDesc* model;

    rotation.vx = effect->angleX;
    rotation.vy = effect->angleY;
    rotation.vz = effect->angleZ;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    model = SEAL_MODEL;
    model->model = g_MagicGlowModel;
    SEAL_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    SEAL_MODEL->uvOffset = 0;
    SEAL_MODEL->color = 0;
    SEAL_MODEL->tpage = 0;
    SEAL_MODEL->clut = 0;
    if (effect->frame >= 12) {
        SEAL_MODEL->color = (effect->frame - 12) * 0x155;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(model, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 24) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->angleX += effect->spinX;
        effect->angleY += effect->spinY;
        effect->angleZ += effect->spinZ;
        effect->frame++;
    }
}

void MagicDrawSeal(void) {
    MagicSealEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    SVECTOR unused;
    MATRIX matrix;
    VECTOR scale;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    if (effect->frame >= FLIGHT_FRAMES) {
        SEAL_MODEL->model = g_MagicSealModel;
        SEAL_MODEL->flags = MODEL_SEMI_TRANS;
        SEAL_MODEL->color = 0x80;
        SEAL_MODEL->uvOffset = 0;
        SEAL_MODEL->tpage = 0x20;
        SEAL_MODEL->clut = 0;
        g_MagicPrimBuffer = BattleModelAddPrims(SEAL_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    } else {
        SHATTER_WORK->model = g_MagicSealModel;
        SHATTER_WORK->otLen = 12;
        SHATTER_WORK->ot = g_cDb->ot;
        SHATTER_WORK->prim = g_MagicPrimBuffer;
        g_MagicPrimBuffer = MagicAddScatteredModel(SHATTER_WORK, effect->frame);
    }
    if (effect->frame >= 14) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicUpdateSeal(void) {
    MagicSealEffect* effect = CURRENT_EFFECT;
    MagicSealEffect* child;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 1) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSeal)];
        child->pos = effect->pos;
        child->size = effect->size;
    }
    if (effect->frame == 14) {
        BattleFixedPointRampInit(1);
    }
    if (effect->frame == 16) {
        BattleFixedPointRampReconfigure(3);
    }
    if (effect->frame == 15) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlow)];
        child->pos = effect->pos;
        child->angleX = 0;
        child->spinX = rand() % 16 + 42;
        child->angleY = 16;
        child->spinY = rand() % 8 + 8;
        child->angleZ = 4;
        child->spinZ = rand() % 24 + 32;
        child->size = effect->glowSize;
    }
    if (effect->frame == 32) {
        BattleQueueTargetImpact(g_MagicTarget);
    }
    if (effect->frame >= 44) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicStartSeal(void) {
    MagicSealEffect* effect;
    s32 radius;

    effect = CURRENT_EFFECT;
    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSeal)];
    BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &effect->pos);
    radius = g_BattleModels[g_MagicTarget].collisionRadius + 0x120;
    if (radius > 1900) {
        radius = 1900;
    }
    effect->size = (radius << 12) / 1000;
    radius += 0x240;
    effect->glowSize = (radius << 12) / 425;
    SHATTER_WORK->model = g_MagicSealModel;
    MagicScatterModel(SHATTER_WORK);
}

void MagicStart(s32 targets, s32 caster) {
    s32 count;
    s32 i;

    g_MagicPageTask = (s32*)&g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    for (i = 0, count = 0; i < 10; i++) {
        if ((targets >> i) & 1) {
            if (++count == 1) {
                g_MagicTarget = i;
            }
        }
    }
    BattleEffectRegister(MagicStartSeal);
    BattleAkaoCommand(0x20, BattleEntityGetStereoPan(targets), 0x16D);
}
