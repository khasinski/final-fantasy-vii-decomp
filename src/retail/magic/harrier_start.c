//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"


typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR targetPos;
    s16 pad14[4];
    s16 target;
    s16 pad1E;
} MagicShotEffect;

extern MagicShotEffect g_BattleEffectSlots[];
extern MATRIX g_MagicShotBasis;
extern u_long g_MagicTexture[];

void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* matrix);
void MagicUpdateShots(void);

void MagicSpawnShots(s32 target, s32 caster) {
    SVECTOR direction;
    MagicShotEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateShots)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[6], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->targetPos);
    effect->target = target;
    direction.vx = (effect->targetPos.vx - effect->pos.vx) / 8;
    direction.vy = (effect->targetPos.vy - effect->pos.vy) / 8;
    direction.vz = (effect->targetPos.vz - effect->pos.vz) / 8;
    BattleMatrixFromDirection(&direction, &g_MagicShotBasis);
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnShots);
    BattlePlaySoundAtActor(0x65, caster, 0x40);
}
