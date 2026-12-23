//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 index; // of the hit
    s16 pad02[15];
} MagicSlashEffect;

extern MagicSlashEffect g_BattleEffectSlots[];
extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern u_long g_MagicTexture[];

void MagicUpdateHits(void);

void MagicStart(s32 targets, s32 caster) {
    g_MagicTargets = targets;
    g_MagicCaster = caster;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdateHits)].index = 0;
}
