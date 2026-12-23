//! PSYQ=3.3 CC1=2.6.3
// slipl
#include "slipl.h"

void MagicSpawnMoon(s32 target, s32 caster) {
    MagicSleepEffect* effect;
    MagicSleepEffect* sparks;
    s16 step;
    s32 rise;
    SVECTOR unused;

    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMoon)];
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    effect->spin = effect->angle = 0;
    effect->pos.vy -= effect->pos.vy >> 1;
    effect->radius = g_BattleModels[target].collisionRadius * 2;
    if (effect->radius > 1900) {
        effect->radius = 1900;
    }
    step = effect->radius / 38;
    effect->radiusStep = MAX(step, 1);
    rise = -(effect->pos.vy * 3 / 55);
    effect->rise = MAX(rise, 22);
    effect->size = 0x400;
    effect->growth = 188;
    effect->target = target;
    sparks = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparks)];
    sparks->pos = effect->pos;
    sparks->radius = g_BattleModels[target].collisionRadius;
    sparks->radiusStep = sparks->radius * 2;
    sparks->rise = g_BattleModels[target].shadowScaleX + g_BattleModels[target].shadowScaleZ;
    sparks->rise = MAX(sparks->rise, 0x1000);
}
