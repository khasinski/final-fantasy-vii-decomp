//! PSYQ=3.3 CC1=2.6.3
#include "jammer.h"

#define ACTOR_COUNT 10

extern s32 g_MagicTargets;

void MagicDrawWave(void);

#define ATTACK_GREEN 0 // of the stage's far color
#define ATTACK_BLUE 0x20
#define ATTACK_PUFF_KINDS 6
#define ATTACK_WAVE_SOUND 0xF6
#include "jammer_attack.c"

void MagicStart(s32 targets, s32 caster) {
    MagicJammerEffect* effect;

    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targets;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[8], &effect->pos);
    BattleEntityGetCenter(targets, &effect->velocity);
    BattlePlaySoundAtActor(0x118, caster, 0);
#ifndef RETAIL_JP
    BattleFixedPointRampUpdateInit(0xF00, 10);
    g_BattleStageFarColor.r = 0;
    g_BattleStageFarColor.g = ATTACK_GREEN;
    g_BattleStageFarColor.b = ATTACK_BLUE;
#endif
}
