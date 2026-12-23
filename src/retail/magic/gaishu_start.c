//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"


typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 pad14[5];
    s16 caster;
} MagicGlowEffect;

extern MagicGlowEffect g_BattleEffectSlots[];
extern s16 g_MagicTargets;
extern SVECTOR g_MagicCenter;
extern u_long g_MagicTexture[];

void MagicUpdateGlow(void);

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &g_MagicCenter);
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdateGlow)].caster = caster;
}
