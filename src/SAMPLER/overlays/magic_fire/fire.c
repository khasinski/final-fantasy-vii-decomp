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
    s16 startFrame;
    s16 frame;
    s16 target;
    s16 boneIndex;
    SVECTOR pos;
    s16 pad0;
    s16 depthBias;
    char pad1[0xC];
} FireData;

extern FireData g_BattleEffectSlots[];

u_long g_FireSpriteFrames[] = {
#include "magic_fire/g_FireSpriteFrames.inc"
};
// 4bpp TIM + four 16-colour CLUTs, uploaded on setup
u_long g_FireTexture[] = {
#include "magic_fire/g_FireTexture.inc"
};
SpriteRenderDesc g_FireSpriteDesc = {g_FireSpriteFrames, {128, 128, 128, 44}, 0, 0};

static void FireRenderSprite(void) {
    FireData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    BattleSetBillboardMatrix(&effect->pos, 0x1000, effect->depthBias);
    g_FireSpriteDesc.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_FireSpriteDesc, g_CurrentDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->frame++;
        if (effect->frame >= SPRITE_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

static void FireAnimationUpdate(void) {
    FireData* child;
    FireData* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_BattlePaused == 0) {
        if (effect->frame == 0) {
            *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->target;
        }
        if (!(effect->frame & 1)) {
            child = &g_BattleEffectSlots[BattleEffectRegister(FireRenderSprite)];
            effect->boneIndex = (effect->boneIndex + (rand() & 0xF) + 1) % g_BattleModels[effect->target].numBones;
            BattleGetPartPosition(effect->target, effect->boneIndex, &child->pos);
            child->depthBias = effect->depthBias;
        }
        effect->frame++;
        if (effect->frame >= SPAWN_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Same as FireAttachToTarget for a single target, with its own texture load;
// nothing calls it.
void FireAttachToSingleTarget(s32 target, s32 callbackArg) {
    FireData* effect;

    BattleSetLoadTimToVram(g_FireTexture, 0, 0, 0);
    effect = &g_BattleEffectSlots[BattleEffectRegister(FireAnimationUpdate)];
    effect->target = target;
    effect->boneIndex = 0;
    effect->depthBias = -g_BattleModels[target].collisionRadius;
}

static void FireAttachToTarget(s32 target, s32 callbackArg) {
    FireData* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(FireAnimationUpdate)];
    effect->target = target;
    effect->boneIndex = 0;
    effect->depthBias = -g_BattleModels[target].collisionRadius;
}

void MAGIC_Fire(s32 targetMask, s32 callbackArg) {
    BattleSetLoadTimToVram(g_FireTexture, 0, 0, 0);
    MagicAnimationRegister(targetMask, callbackArg, 0, FireAttachToTarget);
    BattlePlaySoundCentered(SFX_FIRE);
}
