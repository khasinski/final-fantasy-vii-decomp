//! PSYQ=3.3 CC1=2.6.3
#include "kaeru.h"

extern MagicFrogEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

#define MAX_RADIUS 1266 // of the smoke

void MagicSelectPage(void);

// Sizes the smoke and the circle of stars to the target.
void MagicBeginAnimation(void) {
    MagicFrogEffect* effect = CURRENT_EFFECT;
    MagicFrogEffect* stars;
    s32 radius;
    s16 height;

    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePuffs)];
    BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &effect->pos);
    radius = g_BattleModels[g_MagicTarget].collisionRadius + 224;
    if (radius > MAX_RADIUS) {
        radius = MAX_RADIUS;
    }
    effect->radius = radius;
    effect->width = effect->radius << 1;
    height = effect->pos.vy << 1;
    effect->height = -height;
    effect->scale = (radius << 12) / 450;
    stars = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateStars)];
    stars->pos = effect->pos;
    stars->width = radius;
    stars->radius = (radius << 12) / 1500;
}

// Only the first target is struck.
void MagicStart(s32 targets, s32 caster) {
    s32 count;
    s32 i;

    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    for (i = 0, count = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((targets >> i) & 1) {
            count++;
            if (count == 1) {
                g_MagicTarget = i;
            }
        }
    }
    BattleEffectRegister(MagicBeginAnimation);
    g_MagicNextPuff = 0;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x9B);
}
