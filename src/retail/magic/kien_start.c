//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"


typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR targetPos;
    s16 target;
    s16 caster;
    s16 pad18[4];
} MagicBladeEffect;

extern MagicBladeEffect g_BattleEffectSlots[];
extern u_long g_MagicTexture[];

void MagicUpdateBlade(void);

void MagicSpawnBlade(s32 target, s32 caster) {
    SVECTOR unused;
    MagicBladeEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBlade)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[8], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->targetPos);
    effect->target = target;
    effect->caster = caster;
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnBlade);
    BattlePlaySoundAtActor(0x67, caster, 0x40);
}
