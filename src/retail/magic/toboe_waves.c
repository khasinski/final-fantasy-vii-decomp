//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 scale;
    s16 pad16;
    s16 target;
    s16 pad1A[3];
} MagicWaveEffect;

extern MagicWaveEffect g_BattleEffectSlots[];

void MagicUpdateWaves(void);

void MagicSpawnWaves(s32 target, s32 caster) {
    SVECTOR unused;
    MagicWaveEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateWaves)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[8], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
}
