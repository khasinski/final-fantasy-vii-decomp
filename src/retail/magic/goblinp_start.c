//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 size;
    s16 spread;
    s16 lift;
    s16 height;
    s16 speed;
    s16 acceleration;
    s16 kind;
    s16 pad1A[3];
} MagicPunchEffect;

extern MagicPunchEffect g_BattleEffectSlots[];
extern s32 g_MagicTarget;
extern s32 g_MagicSparkCount;
extern u_long g_MagicTexture[];
extern MagicPunchEffect* g_MagicPageTask;

void MagicUpdatePunch(void);
void MagicSelectPage(void);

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
    BattleAkaoCommand(0x20, BattleEntityGetStereoPan(targets), 0x9E);
}
