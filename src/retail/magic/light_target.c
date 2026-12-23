//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad[7];
    s16 target;
    s16 pad2[2];
} MagicLightEffect;

extern MagicLightEffect g_BattleEffectSlots[];
s32 BattleEffectRegister(void (*callback)(void));
void MagicUpdateLight(void);

void MagicAttachLight(s32 target, s32 caster) {
    MagicLightEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateLight)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    effect->target = target;
}
