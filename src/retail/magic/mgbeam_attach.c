//! PSYQ=3.3 CC1=2.6.3
#include "mgbeam.h"

void MagicAttachTarget(s32 target, s32 caster) {
    SVECTOR direction;
    MagicBeamEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePath)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[6], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
    direction.vx = (effect->velocity.vx - effect->pos.vx) / FLIGHT_FRAMES;
    direction.vy = (effect->velocity.vy - effect->pos.vy) / FLIGHT_FRAMES;
    direction.vz = (effect->velocity.vz - effect->pos.vz) / FLIGHT_FRAMES;
    BattleMatrixFromDirection(&direction, &g_MagicHeading);
}
