//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern s32 g_MagicTargetMask;

void MagicAttachTarget(s32 target, s32 caster);

// The clock of the death sentence.
void MagicCardResolve(s32 target, s32 caster) {
    MagicAttachTarget(target, caster);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargetMask), 0x57);
}
