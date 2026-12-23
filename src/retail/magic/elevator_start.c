//! PSYQ=3.3 CC1=2.6.3
#include "elevator.h"

#define GUN_Z -4500
#define LIFT_RADIUS 3000
#define MUZZLES g_BattleModels[4].boneTransforms

void BattleSpawnSpriteEffect(s32 attacker, s32 actor, BattleModelSub* bone, s16 depth, s32 delay, s32 flags);
void MagicUpdateSplinters(void);
void MagicUpdateVolley(void);

void MagicStart(s32 targets, s32 caster) {
    s32 x = -g_MagicLiftCenter.vx;
    s32 z = GUN_Z - g_MagicLiftCenter.vz;
    s32 i;

    g_MagicGunPos.vx = 0;
    g_MagicGunPos.vy = -1000;
    g_MagicGunPos.vz = GUN_Z;
    g_MagicGunX = x;
    g_MagicGunZ = z;
    g_MagicWallDistance = (x * x + z * z - LIFT_RADIUS * LIFT_RADIUS) >> 12;
    for (i = 0; i < SPLINTER_COUNT; i++) {
        g_MagicSplinters[i].life = 0;
    }
    BattleEffectRegister(MagicFlipPage);
    BattleEffectRegister(MagicUpdateVolley);
    BattleEffectRegister(MagicUpdateSplinters);
    BattleSpawnSpriteEffect(0, 0, &MUZZLES[19], 1500, 0, VOLLEY_FRAMES);
    BattleSpawnSpriteEffect(0, 0, &MUZZLES[35], 1500, 0, VOLLEY_FRAMES);
}
