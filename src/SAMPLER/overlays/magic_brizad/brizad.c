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
    s16 startFrame;
    s16 frame;
    s16 target;
    s16 pad0;
    SVECTOR rot;
    SVECTOR pos;
    char pad1[8];
} BrizadData;

extern BrizadData g_BattleEffectSlots[];

s32 g_BrizadIceModel[] = {
#include "magic_brizad/g_BrizadIceModel.inc"
};

static void BrizadRenderIce(void) {
    MATRIX matrix;
    VECTOR scale;
    BrizadData* effect;
    s32 fade;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    scale.vx = scale.vy = scale.vz = effect->frame * GROWTH_PER_FRAME;
    if (effect->frame < 0) {
        fade = 0;
    } else {
        fade = effect->frame * FADE_PER_FRAME;
    }
    RotMatrixYXZ(&effect->rot, &matrix);
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleSceneModelAddPrims(g_BrizadIceModel, g_CurrentDb->ot, 12, g_BattlePrim, MODEL_SEMI_TRANS, fade,
                                            0, NULL, NULL);
    if (g_BattlePaused == 0) {
        effect->frame++;
        if (effect->frame >= BRIZAD_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

static void BrizadSpawnIce(void) {
    BrizadData* child;
    BrizadData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_BattlePaused == 0) {
        if (effect->frame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(BrizadRenderIce)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            child->rot.vx = child->rot.vy = child->rot.vz = 0;
            *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->target;
            if (effect->frame == 0) {
                effect->startFrame = EFFECT_DONE;
            }
        }
        effect->frame++;
    }
}

// Same as BrizadAttachToTarget; never registered.
static void BrizadAttachToTargetUnused(s32 target, s32 callbackArg) {
    g_BattleEffectSlots[BattleEffectRegister(BrizadSpawnIce)].target = target;
}

static void BrizadAttachToTarget(s32 target, s32 callbackArg) {
    g_BattleEffectSlots[BattleEffectRegister(BrizadSpawnIce)].target = target;
}

void MAGIC_Brizad(s32 targetMask, s32 callbackArg) {
    BattlePlaySoundCentered(SFX_BLIZZARD);
    MagicAnimationRegister(targetMask, callbackArg, 4, BrizadAttachToTarget);
}
