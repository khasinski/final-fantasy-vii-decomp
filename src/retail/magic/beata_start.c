//! PSYQ=3.3 CC1=2.6.3
#include "beata.h"

extern s32* g_MagicPageTask;
extern s16 g_MagicFade;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

void MagicUpdateWind(void) {
    MagicAeroEffect* effect = CURRENT_EFFECT;
    MagicAeroEffect* child;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        BattleFixedPointRampInit(10);
    }
    if (effect->frame == 14) {
        BattleFixedPointRampReconfigure(36);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWall)];
        child->pos = effect->pos;
        child->angle = 0;
        child->spin = -16;
        child->size = (effect->size << 12) / 2200;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCore)];
        child->pos = effect->pos;
        child->pos.vy = -2500;
        child->angle = 0;
        child->spin = -12;
        child->size = (effect->size << 12) / 2400;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparks)];
        child->sparkCount = 0;
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    }
    if (effect->frame >= 14 && effect->frame < 34) {
        g_MagicFade = (effect->frame - 14) * 204;
        if (g_MagicFade > 0x1000) {
            g_MagicFade = 0x1000;
        }
    }
    if (effect->frame >= 64) {
        g_MagicFade = 0x1000 - (effect->frame - 64) * 0x200;
        if (g_MagicFade < 0) {
            g_MagicFade = 0;
        }
    }
    if (effect->frame == 60) {
        for (i = 0; i < 10; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 72) {
        g_MagicFade = 0;
        effect->startFrame = EFFECT_DONE;
    }
    SET_STAGE_FADE(g_MagicFade);
    effect->frame++;
}

void MagicStartWind(void) {
    MagicAeroEffect* effect;
    MagicAeroEffect* slots;

    g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;
    slots = g_BattleEffectSlots;
    effect = &slots[BattleEffectRegister(MagicUpdateWind)];
    BattleEntityGetCenter(g_MagicTargets, &effect->pos);
    effect->size = 0xF00;
    g_MagicCenter = effect->pos;
    MagicInitSparks();
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = (s32*)&g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicStartWind);
    g_MagicTargets = targets;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x8C);
}
