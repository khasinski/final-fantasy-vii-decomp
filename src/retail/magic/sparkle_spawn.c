//! PSYQ=3.3 CC1=2.6.3
#include "sparkle.h"

extern s32 g_MagicTargetCount;

void MagicSpawnSparkles(s32 target, s32 caster) {
    MagicSparkleEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparkles)];

    effect->target = target;
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    effect->pos.vy = 0;
    if (g_MagicTargetCount >= 4) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), SPARKLE_SOUND);
    }
}
