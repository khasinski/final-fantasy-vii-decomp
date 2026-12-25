//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"
#include <libc.h>

// Bolt2 (サンダラ / Thundara), tier 2.

#define SPAWN_LIFETIME 21
#define SHOCKWAVE_LIFETIME 8
#define FLASH_LIFETIME 4
#define IMPACT_LIFETIME 16
#define SPARK_LIFETIME 8

// Flags
#define SPARK_FLIP_X 1
#define SPARK_FLIP_Y 2
#define SPARK_FRAMES1 4 // which of the two spark animations to play

typedef struct {
    s16 StartFrame;
    s16 AnimationFrame;
    SVECTOR Pos;
    s16 TargetIndex;
    u16 Scale;
    s16 ScaleStep;
    u16 Flags; // of the spark sprite, seeded at random
    s16 DepthBias;
    char pad[0xA];
} ThunderaData;

extern ThunderaData g_BattleEffectSlots[];

u_long thundera_flash_frames[13] = {
    8227, 1, 0x20000, 320, 0xFF00FFDB, 0, 0x7C08002C, 0xFF0080, 256, 0xFF000280, 0, 0x7C08002C, 0xFF0080,
};
u_long thundera_spark_frames1[50] = {
    8227, 8, 0x10000, 320, 0xFFE0FFE0, 0x800000, 0x78C8002D, 0x400040, 0x10000, 320, 0xFFE0FFE0, 0x800040,
    0x78C8002D, 0x400040, 0x10000, 320, 0xFFE0FFE0, 0x800080, 0x78C8002D, 0x400040, 0x10000, 320, 0xFFE0FFE0,
    0x8000C0, 0x78C8002D, 0x40003F, 0x10000, 320, 0xFFE0FFE0, 0xC00000, 0x78C8002D, 0x3F0040, 0x10000, 320,
    0xFFE0FFE0, 0xC00040, 0x78C8002D, 0x3F0040, 0x10000, 320, 0xFFE0FFE0, 0xC00080, 0x78C8002D, 0x3F0040, 0x10000,
    320, 0xFFE0FFE0, 0xC000C0, 0x78C8002D, 0x3F003F,
};
u_long thundera_spark_frames2[50] = {
    8227, 8, 0x10000, 256, 0xFFF0FFF0, 0, 0x7908002E, 0x200020, 0x10000, 256, 0xFFF0FFF0, 32, 0x7908002E, 0x200020,
    0x10000, 256, 0xFFF0FFF0, 64, 0x7908002E, 0x200020, 0x10000, 256, 0xFFF0FFF0, 96, 0x7908002E, 0x200020, 0x10000,
    256, 0xFFF0FFF0, 128, 0x7908002E, 0x200020, 0x10000, 256, 0xFFF0FFF0, 160, 0x7908002E, 0x200020, 0x10000, 256,
    0xFFF0FFF0, 192, 0x7908002E, 0x200020, 0x10000, 256, 0xFFF0FFF0, 224, 0x7908002E, 0x20001F,
};
u_long thundera_impact_frames[50] = {
    8227, 8, 0x10000, 320, 0xFFC0FFE0, 0, 0x7848002D, 0x400040, 0x10000, 320, 0xFFC0FFE0, 64, 0x7848002D, 0x400040,
    0x10000, 320, 0xFFC0FFE0, 128, 0x7848002D, 0x400040, 0x10000, 320, 0xFFC0FFE0, 192, 0x7848002D, 0x40003F,
    0x10000, 320, 0xFFC0FFE0, 0x400000, 0x7848002D, 0x400040, 0x10000, 320, 0xFFC0FFE0, 0x400040, 0x7848002D,
    0x400040, 0x10000, 320, 0xFFC0FFE0, 0x400080, 0x7848002D, 0x400040, 0x10000, 320, 0xFFC0FFE0, 0x4000C0,
    0x7848002D, 0x40003F,
};
s32 thundera_shockwave_model[] = {
#include "magic_thundera/thundera_shockwave_model.inc"
};
u_long thundera_texture[] = {
#include "magic_thundera/thundera_texture.inc"
};
SpriteRenderDesc thundera_impact_desc = {thundera_impact_frames, {128, 128, 128, 44}, 0, 0};
u8 thundera_unused[4];

static void ThunderaRenderShockwave(void) {
    MATRIX matrix;
    ModelRenderDesc* desc;
    ThunderaData* effect;
    u16 frame;
    s32 grey;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    frame = effect->AnimationFrame;
    grey = 0x80 - (frame * 0x10);
    matrix.m[0][0] = matrix.m[2][1] = effect->Scale;
    matrix.m[1][2] = -effect->Scale;
    matrix.m[0][1] = matrix.m[0][2] = matrix.m[1][0] = matrix.m[1][1] = matrix.m[2][0] = matrix.m[2][2] = 0;
    matrix.t[0] = effect->Pos.vx;
    matrix.t[1] = effect->Pos.vy;
    matrix.t[2] = effect->Pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    desc = (ModelRenderDesc*)getScratchAddr(0);
    desc->model = thundera_shockwave_model;
    desc->flags = MODEL_SEMI_TRANS;
    desc->uvOffset = 0;
    desc->color = grey;
    desc->tpage = 0x20;
    desc->clut = 0;
    g_BattlePrim = BattleModelAddPrims2(desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->Scale += effect->ScaleStep;
        effect->ScaleStep -= effect->ScaleStep >> 2;
        effect->AnimationFrame++;
        if (effect->AnimationFrame == SHOCKWAVE_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void ThunderaRenderFlash(void) {
    SpriteRenderDesc* desc;
    ThunderaData* effect;
    u8 frame;
    s32 shade;

    desc = (SpriteRenderDesc*)getScratchAddr(0);
    desc->frames = (SpriteAnim*)thundera_flash_frames;
    desc->frameIndex = 0;
    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    frame = effect->AnimationFrame;
    shade = ~(frame << 6);
    desc->color.cd = 0x2C; // POLY_FT4
    desc->color.r = desc->color.g = desc->color.b = shade;
    BattleSetBillboardMatrix(&effect->Pos, 0x2000, effect->DepthBias);
    g_BattlePrim = BattleSpriteAnimAdd(desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
        if (effect->AnimationFrame == FLASH_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void ThunderaRenderImpact(void) {
    ThunderaData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    BattleSetBillboardMatrix(&effect->Pos, 0x3000, effect->DepthBias);
    thundera_impact_desc.frameIndex = effect->AnimationFrame >> 1;
    g_BattlePrim = BattleSpriteAnimAdd(&thundera_impact_desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
        if (effect->AnimationFrame == IMPACT_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void ThunderaRenderSpark(void) {
    MATRIX matrix = {{{0x2000, 0, 0}, {0, 0x2000, 0}, {0, 0, 0x2000}}, {0, 0, 0}};
    s32 flag;
    SpriteRenderDesc* desc;
    ThunderaData* effect;

    desc = (SpriteRenderDesc*)getScratchAddr(0);
    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->Pos, (VECTOR*)matrix.t, &flag);
    matrix.t[2] += effect->DepthBias;
    if (effect->Flags & SPARK_FLIP_X) {
        matrix.m[0][0] = -matrix.m[0][0];
    }
    if (effect->Flags & SPARK_FLIP_Y) {
        matrix.m[1][1] = -matrix.m[1][1];
    }
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    if (effect->Flags & SPARK_FRAMES1) {
        desc->frames = (SpriteAnim*)thundera_spark_frames1;
    } else {
        desc->frames = (SpriteAnim*)thundera_spark_frames2;
    }
    *(u32*)&desc->color = 0x2C808080; // POLY_FT4 at full brightness
    desc->frameIndex = effect->AnimationFrame;
    g_BattlePrim = BattleSpriteAnimAdd(desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
        if (effect->AnimationFrame == SPARK_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void ThunderaSpawnBolt(void) {
    ThunderaData* child;
    ThunderaData* effect;
    u16 frame;
    u16 sparkFrame;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_BattlePaused == 0) {
        if (effect->AnimationFrame == 1) {
            child = &g_BattleEffectSlots[BattleEffectRegister(ThunderaRenderFlash)];
            child->Pos = effect->Pos;
            child->Pos.vy = 0;
            child->DepthBias = effect->DepthBias;
            *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->TargetIndex;
        }
        frame = effect->AnimationFrame;
        if (frame < SPAWN_LIFETIME && !(frame & 1)) {
            child = &g_BattleEffectSlots[BattleEffectRegister(ThunderaRenderShockwave)];
            child->Pos.vx = (effect->Pos.vx + rand() % 2000) - 1000;
            child->Pos.vy = 0;
            child->Pos.vz = (effect->Pos.vz + rand() % 2000) - 1000;
            child->Scale = 0x1000;
            child->ScaleStep = 0x800;
        }
        if (effect->AnimationFrame == 8) {
            child = &g_BattleEffectSlots[BattleEffectRegister(ThunderaRenderImpact)];
            child->Pos = effect->Pos;
            child->DepthBias = effect->DepthBias;
        }
        sparkFrame = effect->AnimationFrame;
        if (sparkFrame < 16) {
            child = &g_BattleEffectSlots[BattleEffectRegister(ThunderaRenderSpark)];
            child->Pos.vx = (effect->Pos.vx + rand() % 1000) - 500;
            child->Pos.vy = effect->Pos.vy - rand() % 1000;
            child->Pos.vz = (effect->Pos.vz + rand() % 1000) - 500;
            child->Flags = rand() & (SPARK_FLIP_X | SPARK_FLIP_Y | SPARK_FRAMES1);
            child->DepthBias = effect->DepthBias;
        }
        effect->AnimationFrame++;
        if (effect->AnimationFrame == SPAWN_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void ThunderaAttachToTarget(s32 target, s32 callbackArg) {
    ThunderaData* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(ThunderaSpawnBolt)];
    effect->Pos = g_BattleModels[target].rootTrans;
    effect->DepthBias = -g_BattleModels[target].collisionRadius;
    effect->TargetIndex = target;
}

void MAGIC_Thundera(s32 targetMask, s32 callbackArg) {
    BattleSetLoadTimToVram(thundera_texture, 0, 0, 0);
    MagicAnimationRegister(targetMask, callbackArg, 0, ThunderaAttachToTarget);
    BattlePlaySoundCentered(SFX_THUNDARA);
}
