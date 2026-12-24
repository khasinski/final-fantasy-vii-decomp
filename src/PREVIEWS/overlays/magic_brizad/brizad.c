//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Ice (ブリザド / Blizzard), tier 1.

typedef struct {
    s16 StartFrame;
    s16 AnimationFrame;
    s16 TargetIndex;
    s16 pad0;
    SVECTOR Rot;
    SVECTOR Pos;
    s16 Scale;
    char pad1[6];
} BrizadData;

// The fade is the GTE depth-cue factor, driving vertex colour toward
// SetFarColor -- black here. Primitives are semi-transparent and blended
// additively, so the model fades to invisible rather than to a dark shape.
#define BRIZAD_LIFETIME 15
#define GROWTH_PER_FRAME (3 * 4096 / (BRIZAD_LIFETIME - 1))
#define FADE_PER_FRAME (4096 / (BRIZAD_LIFETIME - 1))

// ScaleMatrix writes into MATRIX.m, which is s16, so the scale clamps here.
#define SCALE_MAX 0x7FFF

extern BrizadData g_BattleEffectSlots[];
extern u8 brizad_prim_buffer[2][MAGIC_PAGE_SIZE];
extern void* brizad_buffer_ptr;

u8 brizad_ice_model[] = {
#include "magic_brizad/brizad_ice_model.inc"
};
ModelRenderDesc brizad_ice_desc = {brizad_ice_model, MODEL_DEPTH_CUE | MODEL_SEMI_TRANS, 0, 0, 32, 0};

static void BrizadRenderIce(void) {
    MATRIX matrix;
    VECTOR scaleVec;
    BrizadData* effect;
    s16 frame;
    s16 fade;
    s32 growth;
    s32 scale;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    growth = (effect->Scale * GROWTH_PER_FRAME);
    scale = (effect->AnimationFrame * growth) >> 12;
    if (scale > SCALE_MAX) {
        scale = SCALE_MAX;
    }
    scaleVec.vx = scaleVec.vy = scaleVec.vz = scale;
    frame = effect->AnimationFrame;
    if (frame < 0) {
        fade = 0;
    } else {
        fade = frame * FADE_PER_FRAME;
    }
    RotMatrixYXZ(&effect->Rot, &matrix);
    ScaleMatrix(&matrix, &scaleVec);
    matrix.t[0] = effect->Pos.vx;
    matrix.t[1] = effect->Pos.vy;
    matrix.t[2] = effect->Pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    brizad_ice_desc.color = fade;
    brizad_buffer_ptr = BattleModelAddPrims(&brizad_ice_desc, g_cDb->ot, 12, brizad_buffer_ptr);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
        if (effect->AnimationFrame >= BRIZAD_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void BrizadSpawnIce(void) {
    BrizadData* child;
    BrizadData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_BattlePaused == 0) {
        if (effect->AnimationFrame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(BrizadRenderIce)];
            BattleGetPartPosition(effect->TargetIndex, g_BattleModels[effect->TargetIndex].boneIndices[0], &child->Pos);
            child->Rot.vx = child->Rot.vy = child->Rot.vz = 0;
            child->Scale = BattleGetTargetRadius(effect->TargetIndex);
            BattleQueueTargetImpact(effect->TargetIndex);
            if (effect->AnimationFrame == 0) {
                effect->StartFrame = EFFECT_DONE;
            }
        }
        effect->AnimationFrame++;
    }
}

// Same as BrizadAttachToTarget; never registered.
static void BrizadAttachToTargetUnused(s32 target, s32 callbackArg) {
    g_BattleEffectSlots[BattleEffectRegister(BrizadSpawnIce)].TargetIndex = target;
}

static void BrizadAttachToTarget(s32 target, s32 callbackArg) {
    g_BattleEffectSlots[BattleEffectRegister(BrizadSpawnIce)].TargetIndex = target;
}

static void BrizadDoubleBufferFlip(void) {
    BrizadData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    brizad_buffer_ptr = brizad_prim_buffer[effect->AnimationFrame];
    effect->AnimationFrame ^= 1;
    if (g_BattleEffectCount < 2) {
        effect->StartFrame = EFFECT_DONE;
    }
}

void MAGIC_Brizad(s32 targetMask, s32 callbackArg) {
    BattleEffectRegister(BrizadDoubleBufferFlip);
    MagicAnimationRegister(targetMask, callbackArg, 4, BrizadAttachToTarget);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_BattleCurrentTargetMask), SFX_BLIZZARD);
}
