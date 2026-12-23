//! PSYQ=3.3 CC1=2.6.3
#include "nadare.h"

extern s16 g_MagicTargets;
extern u_long g_MagicTexture[];

void MagicUpdateAttack(void) {
    MATRIX unused[2];
    MagicAvalancheEffect* effect = CURRENT_EFFECT;
    MagicAvalancheEffect* child;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWave)];
        child->pos.vx = 0;
        child->pos.vy = 0;
        child->pos.vz = g_MagicSide * -0x2000;
        child->velocity.vz = g_MagicSide * 1000;
    }
    if (effect->frame >= 87 && effect->frame < 94) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpact)];
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                child->pos.vx += rand() % 600 - 300;
                child->pos.vy += rand() % 600 - 300;
                child->pos.vz += rand() % 600 - 300;
            }
        }
    }
    if (effect->frame == 40) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawIce)];
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
            }
        }
        BattleEffectRegister(MagicDropShards);
        BattlePlaySoundAtActor(0x189, -1, 0x40);
    }
    if (effect->frame == 90) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    effect->frame++;
    if (effect->frame == UPDATE_FRAMES) {
#ifndef RETAIL_JP
        BattleFixedPointRampUpdateInit(0, 10);
#endif
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    MagicAvalancheEffect* effect;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
    effect->caster = caster;
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleEntityGetCenter(targets, &effect->velocity);
    if (effect->pos.vz > effect->velocity.vz) {
        g_MagicSide *= -1;
    }
    g_MagicTargets = targets;
    MagicSortShards();
    BattlePlaySoundAtActor(0x18B, caster, 0x40);
#ifndef RETAIL_JP
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = 0;
    g_BattleStageFarColor.b = 0x40;
    BattleFixedPointRampUpdateInit(0xE00, 30);
#endif
}
