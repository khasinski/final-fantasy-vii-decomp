//! PSYQ=3.3 CC1=2.6.3
#include "bushin2.h"

#define MODEL_POS(index) ((SVECTOR*)((u8*)&g_BattleModels->rootTrans + (index) * sizeof(BattleModel)))

extern Bushin2Effect g_BattleEffectSlots[];
extern u_long g_MagicTexture[];
extern s16 g_MagicTargets;
extern SVECTOR g_MagicCenter;
extern u8 g_BattleTargetSlots[]; // targets in the order they are hit
extern u8 g_BattleMenuLocked;

// The caster will walk up to the first target in three steps.
void MagicStart(s32 targets, s32 caster) {
    Bushin2Effect* effect;
    SVECTOR unused;
    s16 distance;
    s32 z;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
    BattleEntityGetCenter(targets, &g_MagicCenter);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBushin)];
    effect->pos.vx = MODEL_POS(caster)->vx;
    effect->pos.vy = MODEL_POS(caster)->vy;
    effect->pos.vz = MODEL_POS(caster)->vz;
    effect->vel.vx = MODEL_POS(g_BattleTargetSlots[0])->vx;
    effect->vel.vy = MODEL_POS(g_BattleTargetSlots[0])->vy;
    effect->vel.vz = MODEL_POS(g_BattleTargetSlots[0])->vz;
    distance = g_BattleModels[g_BattleTargetSlots[0]].collisionRadius + 1500;
    if (effect->vel.vz < effect->pos.vz) {
        z = effect->vel.vz + distance;
    } else {
        z = effect->vel.vz - distance;
    }
    effect->vel.vz = z;
    effect->vel.vx = (effect->vel.vx - effect->pos.vx) / 4;
    effect->vel.vz = (effect->vel.vz - effect->pos.vz) / 4;
    g_BattleStageFarColor.g = 0;
    g_BattleStageFarColor.b = 0;
    g_BattleStageFarColor.r = 0x60;
    BattleFixedPointRampUpdateInit(0x1000, 10);
    g_BattleMenuLocked = 1;
    MagicInitDrops();
}
