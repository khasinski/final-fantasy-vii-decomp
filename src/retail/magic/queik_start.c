//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 pad00[16];
} MagicPageTask;

extern MagicPageTask g_BattleEffectSlots[];
extern MagicPageTask* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);
void MagicSpawnRocks(s32 target, s32 caster);

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 1, MagicSpawnRocks);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x47);
}
