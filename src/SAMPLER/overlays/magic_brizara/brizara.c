//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Ice2 (ブリザラ / Blizzara), tier 2: a spinning ice model shrinks onto the
// target while it fades in.

#define BRIZARA_LIFETIME 20
#define SHRINK_PER_FRAME (3 * 4096 / BRIZARA_LIFETIME)

// The GTE depth-cue factor: 4096 is black, 0 the full vertex colour.
#define FADE_IN_FRAMES 15
#define FADE_PER_FRAME (4096 / FADE_IN_FRAMES)

typedef struct {
    s16 StartFrame;
    s16 AnimationFrame;
    s16 TargetIndex;
    s16 pad0;
    SVECTOR Rot;
    SVECTOR Pos;
    char pad1[8];
} BrizaraData;

extern BrizaraData g_BattleEffectSlots[];

s32 brizara_ice_model[] = {
#include "magic_brizara/brizara_ice_model.inc"
};

static void BrizaraRenderIce(void) {
    MATRIX matrix;
    VECTOR scale;
    s32 count;
    BrizaraData* effect;
    s32 fade;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    scale.vx = scale.vy = scale.vz = effect->AnimationFrame * -SHRINK_PER_FRAME + 3 * 4096;
    if (effect->AnimationFrame < FADE_IN_FRAMES) {
        fade = 4096 - effect->AnimationFrame * FADE_PER_FRAME;
    } else {
        fade = 0;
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
        BattleModelAddPrims(brizara_ice_model, g_cDb->ot, 12, g_BattlePrim, MODEL_SEMI_TRANS, fade, 0, &count, &count);
    if (g_BattlePaused == 0) {
        effect->Rot.vx += 0x100;
        effect->Rot.vy += 0x80;
        effect->Rot.vz += 0x40;
        effect->AnimationFrame++;
        if (effect->AnimationFrame >= BRIZARA_LIFETIME) {
            *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->TargetIndex;
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void BrizaraSpawnIce(void) {
    BrizaraData* child;
    BrizaraData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_BattlePaused == 0) {
        if (effect->AnimationFrame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(BrizaraRenderIce)];
            child->TargetIndex = effect->TargetIndex;
            BattleGetPartPosition(effect->TargetIndex, g_BattleModels[effect->TargetIndex].boneIndices[0], &child->Pos);
            child->Rot.vx = child->Rot.vy = child->Rot.vz = 0;
            if (effect->AnimationFrame == 0) {
                effect->StartFrame = EFFECT_DONE;
            }
        }
        effect->AnimationFrame++;
    }
}

static void BrizaraAttachToTarget(s32 target, s32 callbackArg) {
    g_BattleEffectSlots[BattleEffectRegister(BrizaraSpawnIce)].TargetIndex = target;
}

// Same as BrizaraAttachToTarget; never registered.
static void BrizaraAttachToTargetUnused(s32 target, s32 callbackArg) {
    g_BattleEffectSlots[BattleEffectRegister(BrizaraSpawnIce)].TargetIndex = target;
}

void MAGIC_Brizara(s32 targetMask, s32 callbackArg) {
    BattlePlaySoundCentered(SFX_BLIZZARA);
    MagicAnimationRegister(targetMask, callbackArg, 4, BrizaraAttachToTarget);
}
