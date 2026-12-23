//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR targetPos;
    s16 pad14[4];
    s16 target;
    s16 caster;
} MagicAttackEffect;

extern MagicAttackEffect g_BattleEffectSlots[];
extern u_long g_MagicTexture[];

void MagicDrawBattleImpact(void);

void MagicUpdateAttack(void) {
    MagicAttackEffect* effect = CURRENT_EFFECT;
    MagicAttackEffect* impact;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 22 || effect->frame == 55) {
        impact = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBattleImpact)];
        impact->pos.vx = effect->targetPos.vx;
        impact->pos.vy = effect->targetPos.vy;
        impact->pos.vz = effect->targetPos.vz;
        BattlePlaySoundAtActor(0x155, effect->caster, 0);
    }
    if (effect->frame == 30) {
        BattlePlaySoundAtActor(0x30, effect->caster, 0);
    }
    if (effect->frame == 55) {
        BattleQueueTargetImpact(effect->target);
    }
    if (++effect->frame == 70) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicSpawnAttack(s32 target, s32 caster) {
    MagicAttackEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->targetPos);
    effect->target = target;
    effect->caster = caster;
}

void MagicStart(s32 targets, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnAttack);
}
