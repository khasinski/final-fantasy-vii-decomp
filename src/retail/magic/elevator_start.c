//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 life;
    s16 pad2[17];
} MagicSplinter;

#define SPLINTER_COUNT 600
#define VOLLEY_FRAMES 45
#define GUN_Z -4500
#define LIFT_RADIUS 3000
#define MUZZLES g_BattleModels[4].boneTransforms

extern SVECTOR g_MagicLiftCenter;
extern MagicSplinter g_MagicSplinters[SPLINTER_COUNT];
extern SVECTOR g_MagicGunPos;
extern s32 g_MagicWallDistance;
extern s32 g_MagicGunX;
extern s32 g_MagicGunZ;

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
