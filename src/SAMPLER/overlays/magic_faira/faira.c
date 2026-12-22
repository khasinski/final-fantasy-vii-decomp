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
    s16 StartFrame;
    s16 AnimationFrame;
    SVECTOR Pos;
    s16 Scale;
    char pad[0x12];
} FairaData;

extern FairaData g_BattleEffectSlots[];

u_long faira_texture[] = {
#include "magic_faira/faira_texture.inc"
};
s32 faira_model[] = {
#include "magic_faira/faira_model.inc"
};
SVECTOR faira_rotation = {1024, 1024, 1024, 0};
u16 faira_uv_offsets[4] = {0, 127, 26624, 26751};
MATRIX faira_matrix;

static void FairaRenderModel(void) {
    MATRIX composedMatrix;
    char pad[0x10];
    VECTOR scale;
    FairaData* effect;
    ModelRenderDesc* desc;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    desc = (ModelRenderDesc*)getScratchAddr(0);
    RotMatrixYXZ(&faira_rotation, &faira_matrix);
    scale.vx = scale.vy = scale.vz = effect->Scale;
    ScaleMatrix(&faira_matrix, &scale);
    faira_matrix.t[0] = effect->Pos.vx;
    faira_matrix.t[1] = effect->Pos.vy;
    faira_matrix.t[2] = effect->Pos.vz;
    CompMatrix(&g_BattleWorldView.m, &faira_matrix, &composedMatrix);
    SetRotMatrix(&composedMatrix);
    SetTransMatrix(&composedMatrix);

    desc->model = faira_model;
    desc->flags = MODEL_SEMI_TRANS;
    desc->uvOffset = faira_uv_offsets[effect->AnimationFrame & 3];
    if (effect->AnimationFrame < FADE_IN_FRAMES) {
        desc->color = (effect->AnimationFrame + 1) * 14;
    } else if (effect->AnimationFrame < FADE_OUT_START) {
        desc->color = 0x80;
    } else if (effect->AnimationFrame < LIFETIME) {
        desc->color = (0x80 - ((effect->AnimationFrame - FADE_OUT_START + 1) * 14));
    } else {
        effect->StartFrame = EFFECT_DONE;
        return;
    }

    desc->tpage = ((effect->AnimationFrame >> 3) & 1) | 0x20;
    desc->clut = 0;
    g_BattlePrim = BattleModelAddPrims2(desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
    }
}

static void FairaAttachToTarget(s32 target, s32 callbackArg) {
    FairaData* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(FairaRenderModel)];
    effect->Pos = g_BattleModels[target].rootTrans;
    effect->Scale = g_BattleModels[target].collisionRadius * 24;
    if (effect->Scale < 0) { // overflow
        effect->Scale = SCALE_MAX;
    }
    *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = target;
}

void MAGIC_Faira(s32 targetMask, s32 callbackArg) {
    BattleSetLoadTimToVram(faira_texture, 0, 0, 0);
    MagicAnimationRegister(targetMask, callbackArg, 0, FairaAttachToTarget);
    BattlePlaySoundCentered(SFX_FIRA);
}
