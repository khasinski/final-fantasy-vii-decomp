//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 pad00[15];
    s16 caster;
} MagicDashEffect;

extern MagicDashEffect g_BattleEffectSlots[];
extern CVECTOR g_BattleStageFarColor;
extern s16 g_MagicTargets;
extern SVECTOR g_MagicCenter;
extern u_long g_MagicTexture[];

void BattleFixedPointRampUpdateInit(s32 level, s32 frames);
void MagicUpdateDash(void);

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &g_MagicCenter);
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDash)].caster = caster;
    g_BattleStageFarColor.b = g_BattleStageFarColor.g = 0;
    g_BattleStageFarColor.r = 0x40;
    BattleFixedPointRampUpdateInit(0x1000, 10);
}
