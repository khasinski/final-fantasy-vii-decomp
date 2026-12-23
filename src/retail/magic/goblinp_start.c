//! PSYQ=3.3 CC1=2.6.3
#include "goblinp.h"

extern u_long g_MagicTexture[];
extern MagicPunchEffect* g_MagicPageTask;

// Everything is as large as the target.
void MagicSpawnPunch(void) {
    MagicPunchEffect* effect = CURRENT_EFFECT;
    s32 radius;
    s32 size;
    s32 height;

    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePunch)];
    BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &effect->pos);
    radius = g_BattleModels[g_MagicTarget].collisionRadius + 224;
    if (radius > 1266) {
        radius = 1266;
    }
    size = radius;
    effect->size = size;
    effect->spread = size * 2;
    height = -(effect->pos.vy >> 1);
    effect->lift = height;
    effect->height = height * 3;
    effect->speed = size / 10 + 140;
    effect->acceleration = size / 8 + 55;
}

void MagicStart(s32 targets) {
    s32 i;
    s32 count;

    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    i = 0;
    count = 0;
    for (; i < 10; i++) {
        if ((targets >> i) & 1) {
            if (++count == 1) {
                g_MagicTarget = i;
            }
        }
    }
    BattleEffectRegister(MagicSpawnPunch);
    g_MagicSparkCount = 0;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x9E);
}
