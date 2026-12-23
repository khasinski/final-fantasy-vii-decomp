//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 padC[10];
} MagicGrenadeEffect;

extern MagicGrenadeEffect g_BattleEffectSlots[];
extern s32 g_MagicTargets;
extern u_long g_MagicTexture[];

void MagicUpdate(void);

void MagicStart(s32 targets, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    BattleEntityGetCenter(g_MagicTargets = targets, &g_BattleEffectSlots[BattleEffectRegister(MagicUpdate)].pos);
}
