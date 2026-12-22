//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"
#include <libc.h>

// Fire (ファイア / Fire), tier 1.

#define FIRE_PAGE_SIZE 0x4000

typedef struct {
    s16 StartFrame;
    s16 AnimationFrame;
    s16 TargetIndex;
    s16 BoneIndex;
    SVECTOR Pos;
    s16 pad0;
    s16 DepthBias;
    char pad1[0xC];
} FireData;

extern FireData g_BattleEffectSlots[];
extern u8 fire_prim_buffer[2][FIRE_PAGE_SIZE];
extern void* fire_buffer_ptr;

// 4bpp TIM + four 16-colour CLUTs, uploaded on setup
u_long fire_texture[] = {
#include "magic_fire/fire_texture.inc"
};
u_long fire_sprite_frames[] = {
#include "magic_fire/fire_sprite_frames.inc"
};
SpriteRenderDesc fire_sprite_desc = {fire_sprite_frames, {128, 128, 128, 44}, 0, 0};

static void FireRenderSprite(void) {
    FireData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    BattleSetBillboardMatrix(&effect->Pos, 0x1000, effect->DepthBias);
    fire_sprite_desc.frameIndex = effect->AnimationFrame;
    fire_buffer_ptr = BattleSpriteAnimAdd(&fire_sprite_desc, g_cDb->ot, 12, fire_buffer_ptr);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
        if (effect->AnimationFrame >= 14) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void FireAnimationUpdate(void) {
    char unused[0x10];
    FireData* child;
    FireData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_BattlePaused == 0) {
        if (effect->AnimationFrame == 0) {
            BattleQueueTargetImpact(effect->TargetIndex);
        }
        if (!(effect->AnimationFrame & 1)) {
            child = &g_BattleEffectSlots[BattleEffectRegister(FireRenderSprite)];
            effect->BoneIndex = (effect->BoneIndex + (rand() & 0xF) + 1) % g_BattleModels[effect->TargetIndex].numBones;
            BattleGetPartPosition(effect->TargetIndex, effect->BoneIndex, &child->Pos);
            child->DepthBias = effect->DepthBias;
        }
        effect->AnimationFrame++;
        if (effect->AnimationFrame >= 5) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void FireAttachToTarget(s32 target, s32 callbackArg) {
    FireData* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(FireAnimationUpdate)];
    effect->TargetIndex = target;
    effect->BoneIndex = 0;
    effect->DepthBias = -g_BattleModels[target].collisionRadius;
}

static void FireDoubleBufferFlip(void) {
    FireData* effect;
    u8* buf;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    buf = fire_prim_buffer[1];
    if (g_dbIndex != 0) {
        buf = fire_prim_buffer[0];
    }
    fire_buffer_ptr = buf;

    if (g_BattleEffectCount < 2) {
        effect->StartFrame = EFFECT_DONE;
    }
}

void MAGIC_Fire(s32 targetMask, s32 callbackArg) {
    BattleSetLoadTimToVram(fire_texture, 0, 0, 0);
    MagicAnimationRegister(targetMask, callbackArg, 0, FireAttachToTarget);
    BattleEffectRegister(FireDoubleBufferFlip);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_BattleCurrentTargetMask), SFX_FIRE);
}

void FireUnused(void) { SysNop(); }
