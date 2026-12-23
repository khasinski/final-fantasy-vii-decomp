//! PSYQ=3.3 CC1=2.6.3
#include "berserk.h"

extern u_long g_MagicTexture[]; // the sprites follow the picture

s32 BattleCountSetBits(s32 mask);
void MagicSpawnRage(s32 target, s32 caster);

void MagicStart(s32 targets, s32 caster) {
    s32 step = 0;

    if (BattleCountSetBits(targets) >= 4) {
        step = 8;
    }
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, step, MagicSpawnRage);
}
