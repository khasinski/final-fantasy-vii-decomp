//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// The start of the two ribbons of light: see daichi.c.
extern u_long g_MagicTexture[];

void MagicSpawnLight(s32 target, s32 caster);

void MagicStart(s32 targets, s32 caster) {
    s32 unused[2]; // the original reserves this space

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 0, MagicSpawnLight);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x1DB);
}
