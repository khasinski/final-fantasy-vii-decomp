//! PSYQ=3.3 CC1=2.6.3
#include "laser2.h"

extern Laser2BeamEffect g_BattleEffectSlots[];

void MagicSpawnLaserTarget(s32 target, s32 caster) {
    Laser2BeamEffect* child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateLaserMain)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[8], &child->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &child->vel);
    child->target = target;
    if (child->pos.vz > child->vel.vz) {
        g_MagicLaserDir = -1;
    }
    BattleEffectRegister(MagicUpdateLaserTrails);
}

void MagicStartLaser2(s32 targetMask, s32 caster) {
    s16 i;

    BattleEffectRegister(MagicFlipLaserPage);
    BattleSetLoadTimToVram(g_MagicTimData, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 4, MagicSpawnLaserTarget);
    BattlePlaySoundAtActor(0x6C, caster, 0x40);
    for (i = 0; i < 500; i++) {
        g_MagicTrails[i].active = 0;
    }
}
