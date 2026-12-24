//! PSYQ=3.3 CC1=2.6.3
// The sparkles of a card: the row and the palette of their shape, and their sound.
#include "card_sparkle.h"

extern s32 g_MagicTargetMask;

void MagicSpawnSparkles(s32 target, s32 caster) {
    MagicSparkleEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparkles)];

    effect->target = target;
    effect->part = 0;
    effect->row = CARD_ROW;
    effect->clut = CARD_CLUT;
    effect->tpage = 0x3A;
}

void MagicCardResolve(s32 target, s32 caster) {
    MagicSpawnSparkles(target, caster);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargetMask), CARD_SOUND);
}
