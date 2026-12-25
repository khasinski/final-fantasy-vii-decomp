//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// The two of diamonds on one target: only the disc of sailess.c, with a sound.
extern s32 g_MagicTargetMask;

void MagicSpawnDisc(s32 target, s32 caster);

void MagicCardResolve(s32 target, s32 caster) {
    MagicSpawnDisc(target, caster);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargetMask), SFX_SILENCE);
}
