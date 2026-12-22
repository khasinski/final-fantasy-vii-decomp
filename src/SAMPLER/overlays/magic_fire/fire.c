//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"
#include <libc.h>

// Fire (ファイア / Fire), tier 1.

#define SPRITE_LIFETIME 14
#define SPAWN_LIFETIME 5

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

u_long fire_sprite_frames[] = {
#include "magic_fire/fire_sprite_frames.inc"
};
// 4bpp TIM + four 16-colour CLUTs, uploaded on setup
u_long fire_texture[] = {
#include "magic_fire/fire_texture.inc"
};
SpriteRenderDesc fire_sprite_desc = {fire_sprite_frames, {128, 128, 128, 44}, 0, 0};

static void FireRenderSprite(void) {
    FireData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    BattleSetBillboardMatrix(&effect->Pos, 0x1000, effect->DepthBias);
    fire_sprite_desc.frameIndex = effect->AnimationFrame;
    g_BattlePrim = BattleSpriteAnimAdd(&fire_sprite_desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
        if (effect->AnimationFrame >= SPRITE_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void FireAnimationUpdate(void) {
    FireData* child;
    FireData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_BattlePaused == 0) {
        if (effect->AnimationFrame == 0) {
            *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->TargetIndex;
        }
        if (!(effect->AnimationFrame & 1)) {
            child = &g_BattleEffectSlots[BattleEffectRegister(FireRenderSprite)];
            effect->BoneIndex = (effect->BoneIndex + (rand() & 0xF) + 1) % g_BattleModels[effect->TargetIndex].numBones;
            BattleGetPartPosition(effect->TargetIndex, effect->BoneIndex, &child->Pos);
            child->DepthBias = effect->DepthBias;
        }
        effect->AnimationFrame++;
        if (effect->AnimationFrame >= SPAWN_LIFETIME) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

// Same as FireAttachToTarget for a single target, with its own texture load;
// nothing calls it.
void FireAttachToSingleTarget(s32 target, s32 callbackArg) {
    FireData* effect;

    BattleSetLoadTimToVram(fire_texture, 0, 0, 0);
    effect = &g_BattleEffectSlots[BattleEffectRegister(FireAnimationUpdate)];
    effect->TargetIndex = target;
    effect->BoneIndex = 0;
    effect->DepthBias = -g_BattleModels[target].collisionRadius;
}

static void FireAttachToTarget(s32 target, s32 callbackArg) {
    FireData* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(FireAnimationUpdate)];
    effect->TargetIndex = target;
    effect->BoneIndex = 0;
    effect->DepthBias = -g_BattleModels[target].collisionRadius;
}

void MAGIC_Fire(s32 targetMask, s32 callbackArg) {
    BattleSetLoadTimToVram(fire_texture, 0, 0, 0);
    MagicAnimationRegister(targetMask, callbackArg, 0, FireAttachToTarget);
    BattlePlaySoundCentered(SFX_FIRE);
}
