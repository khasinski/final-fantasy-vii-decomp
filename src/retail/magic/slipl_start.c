//! PSYQ=3.3 CC1=2.6.3
#include "slipl.h"

extern MagicSleepEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

void MagicSpawnMoon(s32 target, s32 caster) {
    MagicSleepEffect* effect;
    MagicSleepEffect* sparks;
    SVECTOR unused; // the original reserves this space
    s32 value;

    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMoon)];
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    effect->spin = effect->angle = 0;
    effect->pos.vy -= effect->pos.vy >> 1;
    effect->radius = (u16)g_BattleModels[target].collisionRadius * 2;
    if (effect->radius > 1900) {
        effect->radius = 1900;
    }
    value = (s16)(effect->radius / 38);
    effect->radiusStep = value > 0 ? value : 1;
    value = -(effect->pos.vy * 3 / 55);
    effect->rise = value < 22 ? 22 : value;
    value = 188;
    effect->size = 0x400;
    effect->growth = value;
    effect->target = target;
    sparks = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparks)];
    sparks->pos = effect->pos;
    sparks->radius = g_BattleModels[target].collisionRadius;
    sparks->radiusStep = sparks->radius * 2;
    sparks->rise = g_BattleModels[target].shadowScaleX + g_BattleModels[target].shadowScaleZ;
    sparks->rise = MAX(sparks->rise, 0x1000);
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 1, MagicSpawnMoon);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x49);
}
