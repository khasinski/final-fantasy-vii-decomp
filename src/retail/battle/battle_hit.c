//! PSYQ=3.3 CC1=2.6.3 COMM=true
// Sprite effects at the points of a model.
#include "battle/battle_private.h"

void BattleSpawnSpriteEffect(s32 attacker, s32 actor, BattleModelSub* bone, s16 depth, s32 delay, s32 flags) {
    BattleSpriteEffectSlot* slot = &g_BattleDetachedSlots[BattleDetachedRegister(BattleSpriteEffectTick)].spriteEffect;

    slot->attacker = attacker;
    slot->actor = actor;
    slot->matrix = bone;
    slot->depth = depth;
    slot->delay = delay;
    slot->flags = flags;
}

void BattleSpawnSpriteEffectAtSubModel(s32 attacker, s32 actor, s32 delay, s32 flags) {
    BattleSpawnSpriteEffect(attacker, actor,
                            &g_BattleModels[actor].boneTransforms[g_BattleModels[actor].boneIndices[6]],
                            g_BattleModels[actor].muzzleDepths[0], delay, flags);
}

void BattleSpawnSpriteEffectAtSubModel2(s32 attacker, s32 actor, s32 delay, s32 flags) {
    BattleSpawnSpriteEffect(attacker, actor,
                            &g_BattleModels[actor].boneTransforms[g_BattleModels[actor].boneIndices[7]],
                            g_BattleModels[actor].muzzleDepths[1], delay, flags);
}

void BattleSpawnSpriteEffectAtBothSubModels(s32 attacker, s32 actor, s32 delay, s32 flags) {
    BattleSpawnSpriteEffect(attacker, actor,
                            &g_BattleModels[actor].boneTransforms[g_BattleModels[actor].boneIndices[6]],
                            g_BattleModels[actor].muzzleDepths[0], delay, flags);
    BattleSpawnSpriteEffect(attacker, actor,
                            &g_BattleModels[actor].boneTransforms[g_BattleModels[actor].boneIndices[7]],
                            g_BattleModels[actor].muzzleDepths[1], delay, flags);
}
