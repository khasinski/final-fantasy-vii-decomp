//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>

s32 BattleEffectRegister(void (*callback)(void));
void MagicFlipPage(void);
void MagicAttachTarget(s32 target, s32 caster);
extern u_long g_MagicTexture[];

void MagicStart(s32 targetMask, s32 caster) {
#ifdef MAGIC_LOAD_FIRST
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targetMask, caster, MAGIC_FRAME_STEP, MagicAttachTarget);
#else
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 4, MagicAttachTarget);
#endif
}
