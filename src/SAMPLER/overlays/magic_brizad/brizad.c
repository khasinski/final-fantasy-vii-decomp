//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Ice (ブリザド / Blizzard), tier 1.

// The fade is the GTE depth-cue factor, driving vertex colour toward
// SetFarColor -- black here. Primitives are semi-transparent and blended
// additively, so the model fades to invisible rather than to a dark shape.
#define BRIZAD_LIFETIME 15
#define GROWTH_PER_FRAME (3 * 4096 / (BRIZAD_LIFETIME - 1))
#define FADE_PER_FRAME (4096 / (BRIZAD_LIFETIME - 1))

typedef struct {
    s16 StartFrame;
    s16 AnimationFrame;
    s16 TargetIndex;
    s16 pad0;
    SVECTOR Rot;
    SVECTOR Pos;
    char pad1[8];
} BrizadData;

extern BrizadData g_BattleEffectSlots[];

s32 brizad_ice_model[] = {
#include "magic_brizad/brizad_ice_model.inc"
};

static void BrizadRenderIce(void) {
    MATRIX matrix;
    VECTOR scale;
    BrizadData* effect;
    s32 fade;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    scale.vx = scale.vy = scale.vz = effect->AnimationFrame * GROWTH_PER_FRAME;
    if (effect->AnimationFrame < 0) {
        fade = 0;
    } else {
        fade = effect->AnimationFrame * FADE_PER_FRAME;
    }
    RotMatrixYXZ(&effect->Rot, &matrix);
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->Pos.vx;
    matrix.t[1] = effect->Pos.vy;
    matrix.t[2] = effect->Pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    g_BattlePrim =
        BattleModelAddPrims(brizad_ice_model, g_cDb->ot, 12, g_BattlePrim, MODEL_SEMI_TRANS, fade, 0, NULL, NULL);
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
            *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->TargetIndex;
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

void MAGIC_Brizad(s32 targetMask, s32 callbackArg) {
    BattlePlaySoundCentered(SFX_BLIZZARD);
    MagicAnimationRegister(targetMask, callbackArg, 4, BrizadAttachToTarget);
}
