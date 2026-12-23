#ifndef RETAIL_MAGIC_WEAPON_MODEL_H
#define RETAIL_MAGIC_WEAPON_MODEL_H

#include "effect.h"

// A weapon file has a single bone.
typedef struct {
    s32 animInProgress;
    s32* boneModels[1];
    BattleModelSub bones[1];
    s16 numBones;
    u8 boneFlags[2];
} BattleWeaponModel;

extern BattleWeaponModel g_BattleWeaponModels[];

#endif
