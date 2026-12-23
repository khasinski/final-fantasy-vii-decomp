//! PSYQ=3.3 CC1=2.6.3
#include "toboe.h"

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnWaves);
    BattlePlaySoundAtActor(0x118, caster, AKAO_PAN_CENTER);
}
