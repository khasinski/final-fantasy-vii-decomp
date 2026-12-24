//! PSYQ=3.3 CC1=2.6.3

#include "breath.h"
#include "play_sound.h"

extern s16 g_MagicMouthBone;

void MagicSpawnPath(s32 target, s32 caster) {
    MagicBreathEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePath)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[g_MagicMouthBone], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
}

void MagicStart(s32 targetMask, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 4, MagicSpawnPath);
    BattlePlaySoundAtActor(0x6B, caster, 0);
    PLAY_SOUND(AKAO_PLAY_SLOT2, AKAO_PAN_CENTER, 0xB2);
}

// The same breath from another part of the caster.
void MagicStartFromBone(s32 targetMask, s32 caster) {
    g_MagicMouthBone = 8;
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 4, MagicSpawnPath);
    BattlePlaySoundAtActor(0x6B, caster, 0);
    PLAY_SOUND(AKAO_PLAY_SLOT2, AKAO_PAN_CENTER, 0xB2);
}
