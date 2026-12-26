//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Reflect (リフレク / Reflect).

// Three rings spawn 8 frames apart, each growing a little faster than the
// last; Scale starts at RING_START_SCALE and gains ScaleStep every frame.
#define RING_LIFETIME 16
#define RING_START_SCALE 0x200

// Fade is the GTE depth cue toward SetFarColor, black here, so a ring
// dissolves into the background as it approaches 0x1000.
#define FADE_START_FRAME 8
#define FADE_PER_FRAME 0x200

typedef struct {
    s16 StartFrame;
    s16 AnimationFrame;
    SVECTOR Pos;
    SVECTOR Rot;
    s16 Scale;
    s16 ScaleStep;
    s16 TargetIndex;
    char pad[6];
} RefrecData;

extern s32 refrec_base_scale;
extern s32 refrec_base_fade;
extern u8 refrec_prim_buffer[2][MAGIC_PAGE_SIZE];
extern void* refrec_buffer_ptr;
extern RefrecData g_BattleEffectSlots[];

static void RefrecMainSetup(s32 targetMask, s32 callbackArg);

u8 refrec_ring_model[] = {
#include "magic_refrec/refrec_ring_model.inc"
};
ModelRenderDesc refrec_ring_desc = {refrec_ring_model, MODEL_DEPTH_CUE | MODEL_SEMI_TRANS, 0, 0, 32, 0};

void MAGIC_Refrec(s32 targetMask, s32 callbackArg) { RefrecMainSetup(targetMask, callbackArg); }

static void RefrecRenderRing(void) {
    VECTOR scale;
    MATRIX matrix;
    RefrecData* effect;
    s32 growth;
    s32 fade;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    growth = (effect->Scale * refrec_base_scale) >> 12;
    scale.vx = scale.vy = scale.vz = growth;
    if (effect->AnimationFrame < FADE_START_FRAME) {
        fade = 0;
    } else {
        fade = (effect->AnimationFrame - FADE_START_FRAME) * FADE_PER_FRAME;
    }
    fade += ((4096 - fade) * refrec_base_fade) >> 12;
    RotMatrixYXZ(&effect->Rot, &matrix);
    matrix.t[0] = effect->Pos.vx;
    matrix.t[1] = effect->Pos.vy;
    matrix.t[2] = effect->Pos.vz;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    refrec_ring_desc.color = fade;
    refrec_buffer_ptr = BattleModelAddPrims(&refrec_ring_desc, g_cDb->ot, 12, refrec_buffer_ptr);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
        if (effect->AnimationFrame >= RING_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        } else {
            effect->Scale += effect->ScaleStep;
        }
    }
}

static void RefrecAnimationUpdate(void) {
    RefrecData* child;
    RefrecData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_BattlePaused == 0) {
        if (effect->AnimationFrame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(RefrecRenderRing)];
            child->Pos = effect->Pos;
            child->Rot = effect->Rot;
            child->Scale = RING_START_SCALE;
            child->ScaleStep = 0x160;
        }
        if (effect->AnimationFrame == 8) {
            child = &g_BattleEffectSlots[BattleEffectRegister(RefrecRenderRing)];
            child->Pos = effect->Pos;
            child->Rot = effect->Rot;
            child->Scale = RING_START_SCALE;
            child->ScaleStep = 0x180;
        }
        if (effect->AnimationFrame == 16) {
            child = &g_BattleEffectSlots[BattleEffectRegister(RefrecRenderRing)];
            child->Pos = effect->Pos;
            child->Rot = effect->Rot;
            child->Scale = RING_START_SCALE;
            child->ScaleStep = 0x1A0;
        }
        if (effect->AnimationFrame == 24) {
            BattleQueueTargetImpact(effect->TargetIndex);
            effect->StartFrame = EFFECT_DONE;
        }
        effect->AnimationFrame++;
    }
}

static void RefrecAttachToTarget(s32 target, s32 callbackArg) {
    BattleModel* model;
    RefrecData* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(RefrecAnimationUpdate)];
    model = &g_BattleModels[target];
    BattleGetPartPosition(target, model->boneIndices[0], &effect->Pos);
    effect->Pos.vx -= (rsin(model->rootRot.vy) * model->collisionRadius) >> 12;
    effect->Pos.vz -= (rcos(model->rootRot.vy) * model->collisionRadius) >> 12;
    effect->Rot = model->rootRot;
    effect->TargetIndex = target;
}

static void RefrecDoubleBufferFlip(void) {
    RefrecData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    refrec_buffer_ptr = refrec_prim_buffer[effect->AnimationFrame];
    effect->AnimationFrame ^= 1;
    if (g_BattleEffectCount < 2) {
        effect->StartFrame = EFFECT_DONE;
    }
}

static void RefrecMainSetup(s32 targetMask, s32 callbackArg) {
    refrec_base_scale = 0x2000;
    refrec_base_fade = 0;
    BattleEffectRegister(RefrecDoubleBufferFlip);
    MagicAnimationRegister(targetMask, callbackArg, 0, RefrecAttachToTarget);
    BattleAkaoCommand(AKAO_PLAY_SOUND, AKAO_PAN_CENTER, SFX_REFLECT);
}
