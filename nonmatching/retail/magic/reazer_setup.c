//! PSYQ=3.3 CC1=2.6.3
#include "reazer.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 radius;
    s16 pad0E[3];
    s16 active;
    s16 pad16[5];
} ReazerSetupEffect;

extern ReazerSetupEffect g_BattleEffectSlots[];

void MagicSetupBeam(void) {
    ReazerSetupEffect* child;
    s32 radius;

    g_BattleEffectSlots[g_BattleEffectCursor].state = -1;
    child = g_BattleEffectSlots + BattleEffectRegister(MagicDrawBeamCore);
    BattleGetPartPosition(g_MagicTargetIndex, g_BattleModels[g_MagicTargetIndex].boneIndices[0], &child->pos);
    radius = g_BattleModels[g_MagicTargetIndex].collisionRadius + 170;
    if (radius > 1266) {
        radius = 1266;
    }
    child->radius = radius;
    child->active = 0;
    BattleGetPartPosition(g_MagicCasterIndex, g_BattleModels[g_MagicCasterIndex].boneIndices[0], &g_MagicCasterPos);
    g_MagicCasterRadius = g_BattleModels[g_MagicCasterIndex].collisionRadius + 300;
    if (g_MagicCasterRadius > 1900) {
        g_MagicCasterRadius = 1900;
    }
}
