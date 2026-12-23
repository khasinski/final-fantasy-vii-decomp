//! PSYQ=3.3 CC1=2.6.3
#include "clock.h"
#include "page_task.h"

extern u_long g_MagicTexture[];

void MagicAttachTarget(s32 target, s32 caster);

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = (s32*)&g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 1, MagicAttachTarget);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x57);
}
