//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Fire2 (ファイラ / Fira), tier 2.

#define FADE_IN_FRAMES 8
#define FADE_OUT_START 16
#define LIFETIME 24

#define SCALE_MAX 0x7FFF

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 scale;
    char pad[0x12];
} FairaData;

extern FairaData g_BattleEffectSlots[];

u_long g_FairaTexture[] = {
#include "magic_faira/g_FairaTexture.inc"
};
s32 g_FairaModel[] = {
#include "magic_faira/g_FairaModel.inc"
};
SVECTOR g_FairaRotation = {1024, 1024, 1024, 0};
u16 g_FairaUvOffsets[4] = {0, 127, 26624, 26751};
MATRIX g_FairaMatrix;

static void FairaRenderModel(void) {
    MATRIX composedMatrix;
    char pad[0x10];
    VECTOR scale;
    FairaData* effect;
    ModelRenderDesc* desc;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    desc = (ModelRenderDesc*)getScratchAddr(0);
    RotMatrixYXZ(&g_FairaRotation, &g_FairaMatrix);
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&g_FairaMatrix, &scale);
    g_FairaMatrix.t[0] = effect->pos.vx;
    g_FairaMatrix.t[1] = effect->pos.vy;
    g_FairaMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_FairaMatrix, &composedMatrix);
    SetRotMatrix(&composedMatrix);
    SetTransMatrix(&composedMatrix);

    desc->model = g_FairaModel;
    desc->flags = MODEL_SEMI_TRANS;
    desc->uvOffset = g_FairaUvOffsets[effect->frame & 3];
    if (effect->frame < FADE_IN_FRAMES) {
        desc->color = (effect->frame + 1) * 14;
    } else if (effect->frame < FADE_OUT_START) {
        desc->color = 0x80;
    } else if (effect->frame < LIFETIME) {
        desc->color = (0x80 - ((effect->frame - FADE_OUT_START + 1) * 14));
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }

    desc->tpage = ((effect->frame >> 3) & 1) | 0x20;
    desc->clut = 0;
    g_BattlePrim = BattleModelAddPrims(desc, g_CurrentDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->frame++;
    }
}

static void FairaAttachToTarget(s32 target, s32 callbackArg) {
    FairaData* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(FairaRenderModel)];
    effect->pos = g_BattleModels[target].rootTrans;
    effect->scale = g_BattleModels[target].collisionRadius * 24;
    if (effect->scale < 0) { // overflow
        effect->scale = SCALE_MAX;
    }
    *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = target;
}

void MAGIC_Faira(s32 targetMask, s32 callbackArg) {
    BattleSetLoadTimToVram(g_FairaTexture, 0, 0, 0);
    MagicAnimationRegister(targetMask, callbackArg, 0, FairaAttachToTarget);
    BattlePlaySoundCentered(SFX_FIRA);
}
