//! PSYQ=3.3 CC1=2.6.3
// kaeru
#include "kaeru.h"

extern s32 g_MagicTarget;

void MagicBeginAnimation(void) {
    MagicFrogEffect* effect = CURRENT_EFFECT;
    MagicFrogEffect* stars;
    s32 radius;
    s16 height;

    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePuffs)];
    BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &effect->pos);
    radius = g_BattleModels[g_MagicTarget].collisionRadius + 224;
    if (radius > 1266) {
        radius = 1266;
    }
    effect->radius = radius;
    effect->width = effect->radius << 1;
    height = effect->pos.vy << 1;
    effect->height = -height;
    effect->distance = (radius << 12) / 450;
    stars = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateStars)];
    stars->pos = effect->pos;
    stars->width = radius;
    stars->radius = (radius << 12) / 1500;
}
