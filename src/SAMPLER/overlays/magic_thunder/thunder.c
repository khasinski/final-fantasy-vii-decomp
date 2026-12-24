//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"
#include <libc.h>

// Bolt (サンダー / Thunder), tier 1.

#define MODEL_LIFETIME 16
#define DIM_START_FRAME 8
#define GREY_FULL 0x80
#define GREY_PER_FRAME 0x10

#define BOLT_LIFETIME 16
#define SPARK_START_FRAME 2
#define IMPACT_LIFETIME 9
#define SPARK_LIFETIME 8

// Flags
#define SPARK_FLIP_X 1
#define SPARK_FLIP_Y 2

typedef struct {
    s16 StartFrame;
    s16 AnimationFrame;
    SVECTOR Pos;
    char pad0[8];
    s16 TargetIndex;
    s16 Scale; // 0x1000 is 1.0
    u16 ScaleStep;
    u16 Flags; // mirror bits of the spark sprite, seeded at random
    s16 DepthBias;
    char pad1[2];
} ThunderData;

extern ThunderData g_BattleEffectSlots[];

u_long thunder_impact_frames[37] = {
    8227, 5, 0x10000, 320, 0xFF00FFD0, 0, 0x7808002C, 0xFF0040, 0x10000, 320, 0xFF00FFD0, 64, 0x7808002C, 0xFF0040,
    0x10000, 320, 0xFF00FFD0, 128, 0x7808002C, 0xFF0040, 0x10000, 320, 0xFF68FFD0, 0x6800C0, 0x7808002C, 0x97003F,
    0x20000, 320, 0xFF68FFF1, 192, 0x7808002C, 0x480020, 256, 0xFFB0FFF1, 224, 0x7808002C, 0x50001F,
};
u_long thunder_spark_frames[50] = {
    8227, 8, 0x10000, 320, 0xFFF0FFF0, 0, 0x7888002D, 0x200020, 0x10000, 320, 0xFFF0FFF0, 32, 0x7888002D, 0x200020,
    0x10000, 320, 0xFFF0FFF0, 64, 0x7888002D, 0x200020, 0x10000, 320, 0xFFF0FFF0, 96, 0x7888002D, 0x200020, 0x10000,
    320, 0xFFF0FFF0, 128, 0x7888002D, 0x200020, 0x10000, 320, 0xFFF0FFF0, 160, 0x7888002D, 0x200020, 0x10000, 320,
    0xFFF0FFF0, 192, 0x7888002D, 0x200020, 0x10000, 320, 0xFFF0FFF0, 224, 0x7888002D, 0x20001F,
};
u_long thunder_model[] = {
#include "magic_thunder/thunder_model.inc"
};
// 4bpp TIM + three 16-colour CLUTs, uploaded on setup
u_long thunder_texture[] = {
#include "magic_thunder/thunder_texture.inc"
};
MATRIX thunder_model_matrix = {
    {
        {0},
    },
    {0},
};
ModelRenderDesc thunder_model_desc = {thunder_model, MODEL_SEMI_TRANS, 0, 128, 32, 0};
SpriteRenderDesc thunder_impact_desc = {thunder_impact_frames, {128, 128, 128, 44}, 0, 0};
SpriteRenderDesc thunder_spark_desc = {thunder_spark_frames, {128, 128, 128, 44}, 0, 0};
u8 thunder_unused[4];

static void ThunderRenderModel(void) {
    MATRIX matrix;
    ThunderData* effect;
    s16 frame;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    frame = effect->AnimationFrame;
    if (frame < DIM_START_FRAME) {
        thunder_model_desc.color = GREY_FULL;
    } else if (frame < MODEL_LIFETIME) {
        thunder_model_desc.color = GREY_FULL - ((frame - DIM_START_FRAME) * GREY_PER_FRAME);
    } else {
        effect->StartFrame = EFFECT_DONE;
        return;
    }

    thunder_model_matrix.m[0][0] = thunder_model_matrix.m[2][1] = effect->Scale;
    thunder_model_matrix.m[1][2] = -effect->Scale;
    thunder_model_matrix.t[0] = effect->Pos.vx;
    thunder_model_matrix.t[1] = effect->Pos.vy;
    thunder_model_matrix.t[2] = effect->Pos.vz;
    CompMatrix(&g_BattleWorldView.m, &thunder_model_matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_BattlePrim = BattleModelAddPrims2(&thunder_model_desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
        effect->Scale += effect->ScaleStep;
    }
}

static void ThunderRenderImpact(void) {
    ThunderData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    BattleSetBillboardMatrix(&effect->Pos, 0x2000, effect->DepthBias);
    thunder_impact_desc.frameIndex = effect->AnimationFrame >> 1;
    g_BattlePrim = BattleSpriteAnimAdd(&thunder_impact_desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
        if (effect->AnimationFrame == IMPACT_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void ThunderRenderSpark(void) {
    MATRIX* matrix;
    ThunderData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    matrix = BattleSetBillboardMatrix(&effect->Pos, 0x2000, effect->DepthBias);
    if (effect->Flags & SPARK_FLIP_X) {
        matrix->m[0][0] = -matrix->m[0][0];
    }
    if (effect->Flags & SPARK_FLIP_Y) {
        matrix->m[1][1] = -matrix->m[1][1];
    }
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    thunder_spark_desc.frameIndex = effect->AnimationFrame;
    g_BattlePrim = BattleSpriteAnimAdd(&thunder_spark_desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
        if (effect->AnimationFrame == SPARK_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void ThunderSpawnBolt(void) {
    ThunderData* child;
    ThunderData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_BattlePaused == 0) {
        if (effect->AnimationFrame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(ThunderRenderImpact)];
            child->Pos = effect->Pos;
            child->Pos.vy = 0;
            child->DepthBias = effect->DepthBias;
            *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->TargetIndex;
            if (effect->AnimationFrame == 0) {
                child = &g_BattleEffectSlots[BattleEffectRegister(ThunderRenderModel)];
                child->Pos = effect->Pos;
                child->Scale = 0x1000;
                child->Pos.vy = 0;
                child->ScaleStep = 0x200;
                child->DepthBias = effect->DepthBias;
            }
        }
        if (effect->AnimationFrame >= SPARK_START_FRAME) {
            child = &g_BattleEffectSlots[BattleEffectRegister(ThunderRenderSpark)];
            child->Pos.vx = (effect->Pos.vx + rand() % 1000) - 500;
            child->Pos.vy = (effect->Pos.vy + rand() % 1000) - 500;
            child->Pos.vz = (effect->Pos.vz + rand() % 1000) - 500;
            child->Flags = rand() & (SPARK_FLIP_X | SPARK_FLIP_Y);
            child->DepthBias = effect->DepthBias;
        }
        effect->AnimationFrame++;
        if (effect->AnimationFrame == BOLT_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void ThunderAttachToTarget(s32 target, s32 callbackArg) {
    ThunderData* effect;

    BattlePlaySoundCentered(SFX_THUNDER);
    effect = &g_BattleEffectSlots[BattleEffectRegister(ThunderSpawnBolt)];
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->Pos);
    effect->TargetIndex = target;
    effect->DepthBias = -g_BattleModels[target].collisionRadius;
}

void MAGIC_Thunder(s32 targetMask, s32 callbackArg) {
    BattleSetLoadTimToVram(thunder_texture, 0, 0, 0);
    MagicAnimationRegister(targetMask, callbackArg, 2, ThunderAttachToTarget);
}
