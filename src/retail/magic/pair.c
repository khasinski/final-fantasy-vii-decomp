//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 target;
    s16 caster;
#ifdef PAIR_WITH_POSITION
    SVECTOR pos;
    u8 pad[16];
#else
    u8 pad[24];
#endif
} MagicPairEffect;

extern MagicPairEffect g_BattleEffectSlots[];
s32 BattleEffectRegister(void (*callback)(void));
void MagicUpdatePair(void);

void MagicAttachTarget(s32 target, s32 caster) {
    MagicPairEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePair)];

    effect->target = target;
    effect->caster = caster;
#ifdef PAIR_WITH_POSITION
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
#endif
}
