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

extern void* thunder_buffer_ptr;
extern ThunderData g_BattleEffectSlots[];
extern u8 thunder_prim_buffer[2][MAGIC_PAGE_SIZE];

static void ThunderMainSetup(s32 targetMask, s32 callbackArg);

u_long thunder_impact_frames[37] = {
    0x2023, 5,
    0x00010000, 0x00000140, 0xFF00FFD0, 0x00000000, 0x7808002C, 0x00FF0040,
    0x00010000, 0x00000140, 0xFF00FFD0, 0x00000040, 0x7808002C, 0x00FF0040,
    0x00010000, 0x00000140, 0xFF00FFD0, 0x00000080, 0x7808002C, 0x00FF0040,
    0x00010000, 0x00000140, 0xFF68FFD0, 0x006800C0, 0x7808002C, 0x0097003F,
    0x00020000, 0x00000140, 0xFF68FFF1, 0x000000C0, 0x7808002C, 0x00480020, 0x00000100, 0xFFB0FFF1, 0x000000E0, 0x7808002C, 0x0050001F,
};
u_long thunder_spark_frames[50] = {
    0x2023, 8,
    0x00010000, 0x00000140, 0xFFF0FFF0, 0x00000000, 0x7888002D, 0x00200020,
    0x00010000, 0x00000140, 0xFFF0FFF0, 0x00000020, 0x7888002D, 0x00200020,
    0x00010000, 0x00000140, 0xFFF0FFF0, 0x00000040, 0x7888002D, 0x00200020,
    0x00010000, 0x00000140, 0xFFF0FFF0, 0x00000060, 0x7888002D, 0x00200020,
    0x00010000, 0x00000140, 0xFFF0FFF0, 0x00000080, 0x7888002D, 0x00200020,
    0x00010000, 0x00000140, 0xFFF0FFF0, 0x000000A0, 0x7888002D, 0x00200020,
    0x00010000, 0x00000140, 0xFFF0FFF0, 0x000000C0, 0x7888002D, 0x00200020,
    0x00010000, 0x00000140, 0xFFF0FFF0, 0x000000E0, 0x7888002D, 0x0020001F,
};
u8 thunder_model_data[] = {
#include "magic_thunder/thunder_model_data.inc"
};
// 8bpp TIM + CLUT, uploaded on setup
u_long thunder_texture[] = {
#include "magic_thunder/thunder_texture.inc"
};
MATRIX thunder_model_matrix = {
    {
        {0},
    },
    {0},
};
ModelRenderDesc thunder_model_desc = {thunder_model_data, MODEL_SEMI_TRANS, 0, 128, 32, 0};
SpriteRenderDesc thunder_impact_desc = {thunder_impact_frames, {128, 128, 128, 44}, 0, 0};
SpriteRenderDesc thunder_spark_desc = {thunder_spark_frames, {128, 128, 128, 44}, 0, 0};

void MAGIC_Thunder(s32 targetMask, s32 callbackArg) { ThunderMainSetup(targetMask, callbackArg); }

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
    thunder_buffer_ptr = BattleModelAddPrims(&thunder_model_desc, g_cDb->ot, 12, thunder_buffer_ptr);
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
    thunder_buffer_ptr = BattleSpriteAnimAdd(&thunder_impact_desc, g_cDb->ot, 12, thunder_buffer_ptr);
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
    thunder_buffer_ptr = BattleSpriteAnimAdd(&thunder_spark_desc, g_cDb->ot, 12, thunder_buffer_ptr);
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
            BattleQueueTargetImpact(effect->TargetIndex);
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

    effect = &g_BattleEffectSlots[BattleEffectRegister(ThunderSpawnBolt)];
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->Pos);
    effect->TargetIndex = target;
    effect->DepthBias = -g_BattleModels[target].collisionRadius;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->Pos), SFX_THUNDER);
}

static void ThunderDoubleBufferFlip(void) {
    ThunderData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    thunder_buffer_ptr = thunder_prim_buffer[effect->AnimationFrame];
    effect->AnimationFrame ^= 1;
    if (g_BattleEffectCount < 2) {
        effect->StartFrame = EFFECT_DONE;
    }
}

static void ThunderMainSetup(s32 targetMask, s32 callbackArg) {
    BattleSetLoadTimToVram(thunder_texture, 0, 0, 0);
    BattleEffectRegister(ThunderDoubleBufferFlip);
    MagicAnimationRegister(targetMask, callbackArg, 2, ThunderAttachToTarget);
}
