//! PSYQ=3.3 CC1=2.6.3
// stop

#include "clock.h"

extern MagicClockEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

s32 BattleEffectRegister(void (*callback)(void));
void MagicSelectPage(void);
void MagicAttachTarget(s32 target, s32 caster);

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 1, MagicAttachTarget);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x57);
}
