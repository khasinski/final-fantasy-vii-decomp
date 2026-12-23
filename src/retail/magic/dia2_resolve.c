//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern s32 g_MagicTargetMask;

void MagicSpawnGem(s32 target, s32 caster);

void MagicCardResolve(s32 target, s32 caster) {
    MagicSpawnGem(target, caster);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargetMask), 0x54);
}
