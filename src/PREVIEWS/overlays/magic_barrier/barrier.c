//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Barrier (バリア / Barrier).

// Frame the shell starts to fade and grow, once all of its faces are out.
#define FADE_START_FRAME 17
#define FADE_LAST_FRAME 7
#define FADE_PER_FRAME 0x200
#define SCALE_BASE 0xC00
#define SCALE_PER_FADE_FRAME 0x180

typedef struct {
    s16 StartFrame;
    s16 AnimationFrame;
    s16 TargetIndex;
    s16 pad0;
    SVECTOR Pos;
    SVECTOR Rot;
    u16 FaceIndex; // 0..3, used as MODEL_MIRROR_X | MODEL_MIRROR_Y
    char pad1[6];
} BarrierData;

extern BarrierData g_BattleEffectSlots[];

extern s32 barrier_base_scale;
extern u8 barrier_prim_buffer[2][MAGIC_PAGE_SIZE];
extern void* barrier_buffer_ptr;

static void BarrierMainSetup(s32 targetMask, s32 callbackArg);

u8 barrier_border_model[212] = {
    48, 0, 0, 0, 0, 0, 12, 254, 202, 1, 0, 0, 0, 0, 0, 0, 215, 255, 0, 0, 12, 254, 0, 0, 229, 2, 0, 0, 47, 254, 237,
    255, 194, 2, 0, 0, 242, 255, 42, 254, 194, 1, 0, 0, 242, 255, 237, 255, 0, 0, 0, 0, 0, 0, 32, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 6, 0, 0, 0, 8, 0, 40, 0, 16, 0, 24, 0, 255, 255, 255, 56, 106, 106, 106, 0, 192, 192, 192, 0, 106, 106,
    106, 0, 0, 0, 32, 0, 8, 0, 40, 0, 192, 192, 192, 56, 106, 106, 106, 0, 255, 255, 255, 0, 106, 106, 106, 0, 16, 0,
    24, 0, 0, 0, 32, 0, 192, 192, 192, 56, 106, 106, 106, 0, 192, 192, 192, 0, 106, 106, 106, 0, 8, 0, 16, 0, 40, 0,
    24, 0, 255, 255, 255, 56, 192, 192, 192, 0, 106, 106, 106, 0, 106, 106, 106, 0, 0, 0, 8, 0, 32, 0, 40, 0, 192,
    192, 192, 56, 255, 255, 255, 0, 106, 106, 106, 0, 106, 106, 106, 0, 16, 0, 0, 0, 24, 0, 32, 0, 192, 192, 192, 56,
    192, 192, 192, 0, 106, 106, 106, 0, 106, 106, 106, 0,
};
u8 barrier_shield_model[84] = {
    24, 0, 0, 0, 47, 254, 237, 255, 194, 2, 0, 0, 242, 255, 42, 254, 194, 1, 0, 0, 242, 255, 237, 255, 0, 0, 0, 0, 0,
    0, 32, 0, 0, 0, 0, 0, 2, 0, 0, 0, 8, 0, 0, 0, 16, 0, 0, 0, 63, 63, 63, 48, 63, 63, 63, 0, 212, 212, 212, 0, 8, 0,
    16, 0, 0, 0, 0, 0, 63, 63, 63, 48, 212, 212, 212, 0, 63, 63, 63, 0, 0, 0, 0, 0,
};
SVECTOR barrier_border_pivot = {0, 0, -500, 0};
ModelRenderDesc barrier_border_desc = {barrier_border_model, 0, 0, 0, 32, 0};
SVECTOR barrier_shield_pivot = {0, 0, -500, 0};
ModelRenderDesc barrier_shield_desc = {barrier_shield_model, 0, 0, 0, 32, 0};

void MAGIC_Barrier(s32 targetMask, s32 callbackArg) { BarrierMainSetup(targetMask, callbackArg); }

// The shell is one quarter drawn four times, mirrored by FaceIndex. The faces
// come in the order 0, 1, 3, 2, so that it grows through adjacent quarters.
static void BarrierRenderBorder(void) {
    MATRIX* matrix;
    VECTOR* scale;
    BarrierData* effect;
    s32 fadeFrame;
    s32 fade;
    s32 faceFlags;

    matrix = (MATRIX*)getScratchAddr(0);
    scale = (VECTOR*)getScratchAddr(8);
    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    fadeFrame = (effect->AnimationFrame + effect->StartFrame) - FADE_START_FRAME;
    if (fadeFrame < 0) {
        scale->vx = scale->vy = scale->vz = (barrier_base_scale * SCALE_BASE) >> 12;
        faceFlags = effect->FaceIndex;
        fade = 0;
    } else if (fadeFrame > FADE_LAST_FRAME) {
        effect->StartFrame = EFFECT_DONE;
        return;
    } else {
        faceFlags = effect->FaceIndex | MODEL_SEMI_TRANS;
        fade = fadeFrame * FADE_PER_FRAME;
        scale->vx = scale->vy = scale->vz =
            (((fadeFrame * SCALE_PER_FADE_FRAME) + SCALE_BASE) * barrier_base_scale) >> 12;
    }

    SetFarColor(0, 0, 0);
    RotMatrixYXZ(&effect->Rot, matrix);
    ScaleMatrix(matrix, scale);
    ApplyMatrix(matrix, &barrier_border_pivot, matrix->t);

    matrix->t[0] += effect->Pos.vx;
    matrix->t[1] += effect->Pos.vy;
    matrix->t[2] += effect->Pos.vz;

    CompMatrix(&g_BattleWorldView.m, matrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);

    barrier_border_desc.flags = faceFlags | MODEL_DEPTH_CUE;
    barrier_border_desc.color = fade;
    barrier_buffer_ptr = BattleModelAddPrims(&barrier_border_desc, g_cDb->ot, 12, barrier_buffer_ptr);

    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
    }
}

static void BarrierRenderShield(void) {
    MATRIX* matrix1;
    MATRIX* matrix2;
    VECTOR* scale1;
    VECTOR* scale2;
    BarrierData* effect;
    s32 fadeFrame;
    s32 faceFlags;
    s32 fade;

    matrix1 = (MATRIX*)getScratchAddr(0);
    matrix2 = (MATRIX*)getScratchAddr(8);
    scale1 = (VECTOR*)getScratchAddr(16);
    scale2 = (VECTOR*)getScratchAddr(20);
    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    fadeFrame = effect->AnimationFrame + effect->StartFrame - FADE_START_FRAME;
    if (fadeFrame < 0) {
        if (effect->AnimationFrame < 6) {
            scale1->vx = scale1->vy = scale1->vz = (effect->AnimationFrame * (barrier_base_scale << 9)) >> 12;
        } else {
            scale1->vx = scale1->vy = scale1->vz = (barrier_base_scale * SCALE_BASE) >> 12;
        }

        scale2->vx = scale2->vy = scale2->vz = (barrier_base_scale * SCALE_BASE) >> 12;

        faceFlags = effect->FaceIndex;
        fade = 0;
    } else if (fadeFrame > FADE_LAST_FRAME) {
        effect->StartFrame = EFFECT_DONE;
        return;
    } else {
        faceFlags = effect->FaceIndex | MODEL_SEMI_TRANS;
        fade = fadeFrame * FADE_PER_FRAME;
        scale1->vx = scale1->vy = scale1->vz = scale2->vx = scale2->vy = scale2->vz =
            (((fadeFrame * SCALE_PER_FADE_FRAME) + SCALE_BASE) * barrier_base_scale) >> 12;
    }

    SetFarColor(0, 0, 0);
    RotMatrixYXZ(&effect->Rot, matrix1);
    *matrix2 = *matrix1;
    ScaleMatrix(matrix1, scale1);
    ScaleMatrix(matrix2, scale2);
    ApplyMatrix(matrix2, &barrier_shield_pivot, matrix1->t);
    matrix1->t[0] += effect->Pos.vx;
    matrix1->t[1] += effect->Pos.vy;
    matrix1->t[2] += effect->Pos.vz;
    CompMatrix(&g_BattleWorldView.m, matrix1, matrix1);
    SetRotMatrix(matrix1);
    SetTransMatrix(matrix1);

    barrier_shield_desc.flags = faceFlags | MODEL_DEPTH_CUE;
    barrier_shield_desc.color = fade;
    barrier_buffer_ptr = BattleModelAddPrims(&barrier_shield_desc, g_cDb->ot, 12, barrier_buffer_ptr);

    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
    }
}

static void BarrierAnimationUpdate(void) {
    BarrierData* effect;
    BarrierData* child;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_BattlePaused != 0) {
        return;
    }

    if (effect->AnimationFrame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(BarrierRenderBorder)];
        child->StartFrame = effect->AnimationFrame;
        child->FaceIndex = 0;
        child->Rot = effect->Rot;
        child->Pos = effect->Pos;
    }

    if (effect->AnimationFrame == 2) {
        child = &g_BattleEffectSlots[BattleEffectRegister(BarrierRenderBorder)];
        child->StartFrame = effect->AnimationFrame;
        child->FaceIndex = 1;
        child->Rot = effect->Rot;
        child->Pos = effect->Pos;
    }

    if (effect->AnimationFrame == 4) {
        child = &g_BattleEffectSlots[BattleEffectRegister(BarrierRenderBorder)];
        child->StartFrame = effect->AnimationFrame;
        child->FaceIndex = 3;
        child->Rot = effect->Rot;
        child->Pos = effect->Pos;
    }

    if (effect->AnimationFrame == 6) {
        child = &g_BattleEffectSlots[BattleEffectRegister(BarrierRenderBorder)];
        child->StartFrame = effect->AnimationFrame;
        child->FaceIndex = 2;
        child->Rot = effect->Rot;
        child->Pos = effect->Pos;
    }

    if (effect->AnimationFrame == 1) {
        child = &g_BattleEffectSlots[BattleEffectRegister(BarrierRenderShield)];
        child->StartFrame = effect->AnimationFrame;
        child->FaceIndex = 0;
        child->Rot = effect->Rot;
        child->Pos = effect->Pos;
    }

    if (effect->AnimationFrame == 3) {
        child = &g_BattleEffectSlots[BattleEffectRegister(BarrierRenderShield)];
        child->StartFrame = effect->AnimationFrame;
        child->FaceIndex = 1;
        child->Rot = effect->Rot;
        child->Pos = effect->Pos;
    }

    if (effect->AnimationFrame == 5) {
        child = &g_BattleEffectSlots[BattleEffectRegister(BarrierRenderShield)];
        child->StartFrame = effect->AnimationFrame;
        child->FaceIndex = 3;
        child->Rot = effect->Rot;
        child->Pos = effect->Pos;
    }

    if (effect->AnimationFrame == 7) {
        child = &g_BattleEffectSlots[BattleEffectRegister(BarrierRenderShield)];
        child->StartFrame = effect->AnimationFrame;
        child->FaceIndex = 2;
        child->Rot = effect->Rot;
        child->Pos = effect->Pos;
    }

    if (effect->AnimationFrame == FADE_START_FRAME) {
        BattleQueueTargetImpact(effect->TargetIndex);
        effect->StartFrame = EFFECT_DONE;
    }

    effect->AnimationFrame++;
}

static void BarrierAttachToTarget(s32 target, s32 callbackArg) {
    BarrierData* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(BarrierAnimationUpdate)];
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->Pos);
    effect->Pos.vx -= (rsin(g_BattleModels[target].rootRot.vy) * g_BattleModels[target].collisionRadius) >> 12;
    effect->Pos.vz -= (rcos(g_BattleModels[target].rootRot.vy) * g_BattleModels[target].collisionRadius) >> 12;
    effect->Rot = g_BattleModels[target].rootRot;
    effect->TargetIndex = target;
}

static void BarrierDoubleBufferFlip(void) {
    BarrierData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    barrier_buffer_ptr = barrier_prim_buffer[effect->AnimationFrame];
    effect->AnimationFrame ^= 1;

    if (g_BattleEffectCount < 2) {
        effect->StartFrame = EFFECT_DONE;
    }
}

static void BarrierMainSetup(s32 targetMask, s32 callbackArg) {
    barrier_base_scale = 0x3000;
    BattleEffectRegister(BarrierDoubleBufferFlip);
    MagicAnimationRegister(targetMask, callbackArg, 4, BarrierAttachToTarget);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targetMask), SFX_BARRIER);
}
