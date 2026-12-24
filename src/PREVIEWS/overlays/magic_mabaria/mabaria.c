//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// MBarrier (マバリア / MBarrier).

// Scale before mabaria_base_scale is applied: 0.25, growing to just under 4.0.
#define GROWTH_TOTAL 0x3BFF
#define SCALE_BASE 0x400

// Fade is the GTE depth cue toward SetFarColor, black here, reaching 0xE00 on
// frame 15. Drawn semi-transparent and blended additively, so black vanishes.
#define MABARIA_LIFETIME 16
#define FADE_START_FRAME 8
#define FADE_PER_FRAME 0x200

typedef struct {
    s16 StartFrame;
    s16 AnimationFrame;
    SVECTOR Pos;
    SVECTOR Rot;
    s16 TargetIndex;
    char pad[0xA];
} MabariaData;

extern s32 mabaria_base_scale;
extern s32 mabaria_base_fade;
extern MabariaData g_BattleEffectSlots[];

extern u8 mabaria_prim_buffer[2][MAGIC_PAGE_SIZE];
extern void* mabaria_buffer_ptr;

static void MabariaMainSetup(s32 targetMask, s32 callbackArg);

u8 mabaria_model[] = {
#include "magic_mabaria/mabaria_model.inc"
};
ModelRenderDesc mabaria_model_desc = {mabaria_model, MODEL_DEPTH_CUE | MODEL_SEMI_TRANS, 0, 0, 32, 0};

void MAGIC_MBarrier(s32 targetMask, s32 callbackArg) { MabariaMainSetup(targetMask, callbackArg); }

static void MabariaRenderShell(void) {
    MabariaData* effect;
    s32 growth;
    MATRIX matrix;
    s32 fade;
    VECTOR scale;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    growth = effect->AnimationFrame * GROWTH_TOTAL / MABARIA_LIFETIME;
    scale.vx = scale.vy = scale.vz = ((growth + SCALE_BASE) * mabaria_base_scale) >> 12;
    if (effect->AnimationFrame < FADE_START_FRAME) {
        fade = 0;
    } else {
        fade = (effect->AnimationFrame - FADE_START_FRAME) * FADE_PER_FRAME;
    }
    fade += ((4096 - fade) * mabaria_base_fade) >> 12;
    RotMatrixYXZ(&effect->Rot, &matrix);
    matrix.t[0] = effect->Pos.vx;
    matrix.t[1] = effect->Pos.vy;
    matrix.t[2] = effect->Pos.vz;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    mabaria_model_desc.color = fade;
    mabaria_buffer_ptr = BattleModelAddPrims(&mabaria_model_desc, g_cDb->ot, 12, mabaria_buffer_ptr);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
        if (effect->AnimationFrame >= MABARIA_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void MabariaAnimationUpdate(void) {
    MabariaData* effect;
    MabariaData* child;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_BattlePaused != 0) {
        return;
    }

    if (effect->AnimationFrame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MabariaRenderShell)];
        child->Pos = effect->Pos;
        child->Rot = effect->Rot;
    }

    if (effect->AnimationFrame == 4) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MabariaRenderShell)];
        child->Pos = effect->Pos;
        child->Rot = effect->Rot;
    }

    if (effect->AnimationFrame == 8) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MabariaRenderShell)];
        child->Pos = effect->Pos;
        child->Rot = effect->Rot;
    }

    if (effect->AnimationFrame == 16) {
        BattleQueueTargetImpact(effect->TargetIndex);
        effect->StartFrame = EFFECT_DONE;
    }

    effect->AnimationFrame++;
}

static void MabariaAttachToTarget(s32 target, s32 callbackArg) {
    MabariaData* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(MabariaAnimationUpdate)];
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->Pos);
    effect->Pos.vx -= (rsin(g_BattleModels[target].rootRot.vy) * g_BattleModels[target].collisionRadius) >> 12;
    effect->Pos.vz -= (rcos(g_BattleModels[target].rootRot.vy) * g_BattleModels[target].collisionRadius) >> 12;
    effect->Rot = g_BattleModels[target].rootRot;
    effect->TargetIndex = target;
}

static void MabariaDoubleBufferFlip(void) {
    MabariaData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    mabaria_buffer_ptr = mabaria_prim_buffer[effect->AnimationFrame];
    effect->AnimationFrame ^= 1;
    if (g_BattleEffectCount < 2) {
        effect->StartFrame = EFFECT_DONE;
    }
}

static void MabariaMainSetup(s32 targetMask, s32 callbackArg) {
    mabaria_base_scale = 0x2000;
    mabaria_base_fade = 0;
    BattleEffectRegister(MabariaDoubleBufferFlip);
    MagicAnimationRegister(targetMask, callbackArg, 0, MabariaAttachToTarget);
    BattleAkaoCommand(AKAO_PLAY_SOUND, AKAO_PAN_CENTER, SFX_MBARIA);
}
