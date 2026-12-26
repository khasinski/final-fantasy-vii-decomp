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
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 target;
    u16 scale;
    s16 scaleStep;
    u16 flags; // of the spark sprite, seeded at random
    s16 depthBias;
    char pad[0xA];
} ThunderaData;

extern ThunderaData g_BattleEffectSlots[];

u_long g_ThunderaFlashFrames[13] = {
    8227, 1, 0x20000, 320, 0xFF00FFDB, 0, 0x7C08002C, 0xFF0080, 256, 0xFF000280, 0, 0x7C08002C, 0xFF0080,
};
u_long g_ThunderaSparkFrames1[50] = {
    8227, 8, 0x10000, 320, 0xFFE0FFE0, 0x800000, 0x78C8002D, 0x400040, 0x10000, 320, 0xFFE0FFE0, 0x800040,
    0x78C8002D, 0x400040, 0x10000, 320, 0xFFE0FFE0, 0x800080, 0x78C8002D, 0x400040, 0x10000, 320, 0xFFE0FFE0,
    0x8000C0, 0x78C8002D, 0x40003F, 0x10000, 320, 0xFFE0FFE0, 0xC00000, 0x78C8002D, 0x3F0040, 0x10000, 320,
    0xFFE0FFE0, 0xC00040, 0x78C8002D, 0x3F0040, 0x10000, 320, 0xFFE0FFE0, 0xC00080, 0x78C8002D, 0x3F0040, 0x10000,
    320, 0xFFE0FFE0, 0xC000C0, 0x78C8002D, 0x3F003F,
};
u_long g_ThunderaSparkFrames2[50] = {
    8227, 8, 0x10000, 256, 0xFFF0FFF0, 0, 0x7908002E, 0x200020, 0x10000, 256, 0xFFF0FFF0, 32, 0x7908002E, 0x200020,
    0x10000, 256, 0xFFF0FFF0, 64, 0x7908002E, 0x200020, 0x10000, 256, 0xFFF0FFF0, 96, 0x7908002E, 0x200020, 0x10000,
    256, 0xFFF0FFF0, 128, 0x7908002E, 0x200020, 0x10000, 256, 0xFFF0FFF0, 160, 0x7908002E, 0x200020, 0x10000, 256,
    0xFFF0FFF0, 192, 0x7908002E, 0x200020, 0x10000, 256, 0xFFF0FFF0, 224, 0x7908002E, 0x20001F,
};
u_long g_ThunderaImpactFrames[50] = {
    8227, 8, 0x10000, 320, 0xFFC0FFE0, 0, 0x7848002D, 0x400040, 0x10000, 320, 0xFFC0FFE0, 64, 0x7848002D, 0x400040,
    0x10000, 320, 0xFFC0FFE0, 128, 0x7848002D, 0x400040, 0x10000, 320, 0xFFC0FFE0, 192, 0x7848002D, 0x40003F,
    0x10000, 320, 0xFFC0FFE0, 0x400000, 0x7848002D, 0x400040, 0x10000, 320, 0xFFC0FFE0, 0x400040, 0x7848002D,
    0x400040, 0x10000, 320, 0xFFC0FFE0, 0x400080, 0x7848002D, 0x400040, 0x10000, 320, 0xFFC0FFE0, 0x4000C0,
    0x7848002D, 0x40003F,
};
s32 g_ThunderaShockwaveModel[] = {
#include "magic_thundera/g_ThunderaShockwaveModel.inc"
};
u_long g_ThunderaTexture[] = {
#include "magic_thundera/g_ThunderaTexture.inc"
};
SpriteRenderDesc g_ThunderaImpactDesc = {g_ThunderaImpactFrames, {128, 128, 128, 44}, 0, 0};
u8 g_ThunderaUnused[4];

static void ThunderaRenderShockwave(void) {
    MATRIX matrix;
    ModelRenderDesc* desc;
    ThunderaData* effect;
    u16 frame;
    s32 grey;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    frame = effect->frame;
    grey = 0x80 - (frame * 0x10);
    matrix.m[0][0] = matrix.m[2][1] = effect->scale;
    matrix.m[1][2] = -effect->scale;
    matrix.m[0][1] = matrix.m[0][2] = matrix.m[1][0] = matrix.m[1][1] = matrix.m[2][0] = matrix.m[2][2] = 0;
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    desc = (ModelRenderDesc*)getScratchAddr(0);
    desc->model = g_ThunderaShockwaveModel;
    desc->flags = MODEL_SEMI_TRANS;
    desc->uvOffset = 0;
    desc->color = grey;
    desc->tpage = 0x20;
    desc->clut = 0;
    g_BattlePrim = BattleModelAddPrims(desc, g_CurrentDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->scale += effect->scaleStep;
        effect->scaleStep -= effect->scaleStep >> 2;
        effect->frame++;
        if (effect->frame == SHOCKWAVE_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

static void ThunderaRenderFlash(void) {
    SpriteRenderDesc* desc;
    ThunderaData* effect;
    u8 frame;
    s32 shade;

    desc = (SpriteRenderDesc*)getScratchAddr(0);
    desc->frames = (SpriteAnim*)g_ThunderaFlashFrames;
    desc->frameIndex = 0;
    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    frame = effect->frame;
    shade = ~(frame << 6);
    desc->color.cd = 0x2C; // POLY_FT4
    desc->color.r = desc->color.g = desc->color.b = shade;
    BattleSetBillboardMatrix(&effect->pos, 0x2000, effect->depthBias);
    g_BattlePrim = BattleSpriteAnimAdd(desc, g_CurrentDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->frame++;
        if (effect->frame == FLASH_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

static void ThunderaRenderImpact(void) {
    ThunderaData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    BattleSetBillboardMatrix(&effect->pos, 0x3000, effect->depthBias);
    g_ThunderaImpactDesc.frameIndex = effect->frame >> 1;
    g_BattlePrim = BattleSpriteAnimAdd(&g_ThunderaImpactDesc, g_CurrentDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->frame++;
        if (effect->frame == IMPACT_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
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
    RotTrans(&effect->pos, (VECTOR*)matrix.t, &flag);
    matrix.t[2] += effect->depthBias;
    if (effect->flags & SPARK_FLIP_X) {
        matrix.m[0][0] = -matrix.m[0][0];
    }
    if (effect->flags & SPARK_FLIP_Y) {
        matrix.m[1][1] = -matrix.m[1][1];
    }
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    if (effect->flags & SPARK_FRAMES1) {
        desc->frames = (SpriteAnim*)g_ThunderaSparkFrames1;
    } else {
        desc->frames = (SpriteAnim*)g_ThunderaSparkFrames2;
    }
    *(u32*)&desc->color = 0x2C808080; // POLY_FT4 at full brightness
    desc->frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(desc, g_CurrentDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->frame++;
        if (effect->frame == SPARK_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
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
        if (effect->frame == 1) {
            child = &g_BattleEffectSlots[BattleEffectRegister(ThunderaRenderFlash)];
            child->pos = effect->pos;
            child->pos.vy = 0;
            child->depthBias = effect->depthBias;
            *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->target;
        }
        frame = effect->frame;
        if (frame < SPAWN_LIFETIME && !(frame & 1)) {
            child = &g_BattleEffectSlots[BattleEffectRegister(ThunderaRenderShockwave)];
            child->pos.vx = (effect->pos.vx + rand() % 2000) - 1000;
            child->pos.vy = 0;
            child->pos.vz = (effect->pos.vz + rand() % 2000) - 1000;
            child->scale = 0x1000;
            child->scaleStep = 0x800;
        }
        if (effect->frame == 8) {
            child = &g_BattleEffectSlots[BattleEffectRegister(ThunderaRenderImpact)];
            child->pos = effect->pos;
            child->depthBias = effect->depthBias;
        }
        sparkFrame = effect->frame;
        if (sparkFrame < 16) {
            child = &g_BattleEffectSlots[BattleEffectRegister(ThunderaRenderSpark)];
            child->pos.vx = (effect->pos.vx + rand() % 1000) - 500;
            child->pos.vy = effect->pos.vy - rand() % 1000;
            child->pos.vz = (effect->pos.vz + rand() % 1000) - 500;
            child->flags = rand() & (SPARK_FLIP_X | SPARK_FLIP_Y | SPARK_FRAMES1);
            child->depthBias = effect->depthBias;
        }
        effect->frame++;
        if (effect->frame == SPAWN_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

static void ThunderaAttachToTarget(s32 target, s32 callbackArg) {
    ThunderaData* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(ThunderaSpawnBolt)];
    effect->pos = g_BattleModels[target].rootTrans;
    effect->depthBias = -g_BattleModels[target].collisionRadius;
    effect->target = target;
}

void MAGIC_Thundera(s32 targetMask, s32 callbackArg) {
    BattleSetLoadTimToVram(g_ThunderaTexture, 0, 0, 0);
    MagicAnimationRegister(targetMask, callbackArg, 0, ThunderaAttachToTarget);
    BattlePlaySoundCentered(SFX_THUNDARA);
}
