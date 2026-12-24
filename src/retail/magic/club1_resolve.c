//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern s32 g_MagicTargetMask;

void MagicSpawnRocks(s32 target, s32 caster);

void MagicCardResolve(s32 target, s32 caster) {
    MagicSpawnRocks(target, caster);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargetMask), SFX_QUAKE);
}
