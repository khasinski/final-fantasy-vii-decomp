//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>

typedef struct {
    s16 target;
    s16 frame;
    SVECTOR pos;
    u8 pad[20];
} MagicTargetEffect;

extern MagicTargetEffect g_BattleEffectSlots[];
s32 BattleEffectRegister(void (*callback)(void));
void MagicUpdateTarget(void);

void MagicAttachTarget(s32 target, s32 caster) {
    MagicTargetEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateTarget)];

    effect->target = target;
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
}
