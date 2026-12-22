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

extern u8 faira_prim_buffer[2][MAGIC_PAGE_SIZE];
extern void* faira_buffer_ptr;
extern FairaData g_BattleEffectSlots[];

extern MATRIX faira_matrix;

static void FairaMainSetup(s32 targetMask, s32 callbackArg);

u_long faira_texture[] = {
#include "magic_faira/faira_texture.inc"
};
s32 faira_model[] = {
#include "magic_faira/faira_model.inc"
};
SVECTOR faira_rotation = {1024, 1024, 1024, 0};
u16 faira_uv_offsets[4] = {0, 127, 26624, 26751};

void MAGIC_Faira(s32 targetMask, s32 callbackArg) { FairaMainSetup(targetMask, callbackArg); }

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
    faira_buffer_ptr = BattleModelAddPrims(desc, g_cDb->ot, 12, faira_buffer_ptr);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
    }
}

static void FairaAttachToTarget(s32 target, s32 callbackArg) {
    FairaData* effect;
    s32 scale;

    effect = &g_BattleEffectSlots[BattleEffectRegister(FairaRenderModel)];
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->Pos);
    effect->Pos.vy = 0;
    scale = BattleGetTargetRadius(target);
    if (scale > SCALE_MAX) {
        scale = SCALE_MAX;
    }
    effect->Scale = scale;
    BattleQueueTargetImpact(target);
}

static void FairaDoubleBufferFlip(void) {
    FairaData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    faira_buffer_ptr = &faira_prim_buffer[effect->AnimationFrame];
    effect->AnimationFrame ^= 1;
    if (g_BattleEffectCount < 2) {
        effect->StartFrame = EFFECT_DONE;
    }
}

static void FairaMainSetup(s32 targetMask, s32 callbackArg) {
    BattleSetLoadTimToVram(faira_texture, 0, 0, 0);
    BattleEffectRegister(FairaDoubleBufferFlip);
    MagicAnimationRegister(targetMask, callbackArg, 0, FairaAttachToTarget);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targetMask), SFX_FIRA);
}
