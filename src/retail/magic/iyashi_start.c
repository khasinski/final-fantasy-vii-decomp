//! PSYQ=3.3 CC1=2.6.3

#include "iyashi.h"

extern u8 g_MagicPages[2][0x10000];
extern u_long g_MagicTexture[];
void MagicUpdateHeal(void);

void MagicFlipPage(void) {
    MagicHealEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    g_MagicPrimBuffer = g_MagicPages[effect->frame];
    if (g_BattleEffectCount < 2) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame ^= 1;
}

void MagicStart(s32 targetMask, s32 caster) {
    s32 i;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    BattleEffectRegister(MagicUpdateHeal);
    g_MagicTargets = targetMask;
    g_MagicCaster = caster;
    g_MagicCasterModel = &g_BattleModels[caster];
    // stageMatrix, rootRot and rootTrans have the layout of a BattleModelSub
    g_MagicCasterPos = &((BattleModelSub*)&g_BattleModels[caster].stageMatrix)->trans;
    for (i = 0; i < RIBBON_COUNT; i++) {
        g_MagicRibbons[i].used = 0;
    }
}
