//! PSYQ=3.3 CC1=2.6.3
// The sparkles of a card: the row and the palette of their shape, and their sound.
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    u8 pad0C;
    u8 row;
    s16 clut;
    s16 scale;
    s16 target;
    s16 part;
    s16 tpage;
    s16 pad18[4];
} MagicSparkleEffect;

extern MagicSparkleEffect g_BattleEffectSlots[];
extern s32 g_MagicTargetMask;

void MagicUpdateSparkles(void);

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
