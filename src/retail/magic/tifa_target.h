#ifndef RETAIL_MAGIC_TIFA_TARGET_H
#define RETAIL_MAGIC_TIFA_TARGET_H

#include "tifa.h"

// Meteodrive, Meteor Strike and Final Heaven move the target around. Models that stand on the same spot
// (parts of one enemy) go with it.

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define MODEL_LIFTED (BATTLE_MODEL_NO_CURSOR | BATTLE_MODEL_NO_SHADOW)

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 rotStep;
    s16 pad0E;
    s16 riseSpeed;
    s16 fallSpeed;
    s16 target;
    s16 pad16[5];
} TifaTargetEffect;

extern TifaTargetEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicTargetHome;
extern SVECTOR g_MagicTargetHomeRot;
extern u8 g_MagicTargetFlags;
extern SVECTOR g_MagicTargetHead;
extern SVECTOR g_MagicTargetFeet;
extern SVECTOR g_MagicTifaChargePos;
extern SVECTOR g_MagicTargetMove; // pad: the target falls over the other way; Final Heaven has its height in vy
extern s32 g_MagicLinkedModels[10];
extern s32 g_MagicLinkedCount;
extern u8 g_MagicLinkedFlags[10];

// Macros and not functions, because the original keeps the counter in one variable of the caller.
#define SAVE_TARGET(target)                                                                                            \
    g_MagicTargetHome = g_BattleModels[target].rootTrans;                                                              \
    g_MagicTargetHomeRot = g_BattleModels[target].rootRot;                                                             \
    g_MagicTargetFlags = g_BattleModels[target].specialFlags

#define LIFT_TARGET(target, i)                                                                                         \
    g_BattleModels[target].specialFlags |= MODEL_LIFTED;                                                               \
    g_MagicLinkedCount = 0;                                                                                            \
    for (i = 0; i < 10; i++) {                                                                                         \
        if (i != target && g_BattleModels[i].rootTrans.vx == g_MagicTargetHome.vx &&                                   \
            g_BattleModels[i].rootTrans.vz == g_MagicTargetHome.vz) {                                                  \
            g_MagicLinkedFlags[i] = g_BattleModels[i].specialFlags;                                                    \
            g_BattleModels[i].specialFlags |= MODEL_LIFTED;                                                            \
            g_MagicLinkedModels[g_MagicLinkedCount] = i;                                                               \
            g_MagicLinkedCount++;                                                                                      \
        }                                                                                                              \
    }

#define MOVE_LINKED_MODELS(target, i)                                                                                  \
    for (i = 0; i < g_MagicLinkedCount; i++) {                                                                         \
        g_BattleModels[g_MagicLinkedModels[i]].rootTrans = g_BattleModels[target].rootTrans;                           \
        g_BattleModels[g_MagicLinkedModels[i]].rootRot = g_BattleModels[target].rootRot;                               \
    }

#define RESTORE_MODEL(id, flags)                                                                                       \
    g_BattleModels[id].rootTrans = g_MagicTargetHome;                                                                  \
    g_BattleModels[id].rootRot = g_MagicTargetHomeRot;                                                                 \
    if (!((flags) & BATTLE_MODEL_NO_SHADOW)) {                                                                         \
        g_BattleModels[id].specialFlags &= ~BATTLE_MODEL_NO_SHADOW;                                                    \
    }                                                                                                                  \
    if (!((flags) & BATTLE_MODEL_NO_CURSOR)) {                                                                         \
        g_BattleModels[id].specialFlags &= ~BATTLE_MODEL_NO_CURSOR;                                                    \
    }

#define RESTORE_LINKED_MODELS(i, id)                                                                                   \
    for (i = 0; i < g_MagicLinkedCount; i++) {                                                                         \
        id = g_MagicLinkedModels[i];                                                                                   \
        RESTORE_MODEL(id, g_MagicLinkedFlags[id])                                                                      \
    }

#endif
