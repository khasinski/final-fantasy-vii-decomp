//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 padC[10];
} MagicBrandEffect;

extern MagicBrandEffect g_BattleEffectSlots[];
extern u_long g_MagicTexture[];

void MagicSpawnBrand(s32 target, s32 caster);
void MagicUpdateSounds(void);

void MagicStart(s32 targets, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 0, MagicSpawnBrand);
    BattleEntityGetCenter(targets, &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSounds)].pos);
}
