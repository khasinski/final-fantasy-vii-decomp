//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>

s32 BattleEffectRegister(void (*callback)(void));
void BattlePlaySoundAtActor(); // called without a prototype
void MagicFlipPage(void);
void MagicAttachLight(s32 target, s32 caster);
extern u_long g_MagicTexture[];
extern u_long g_MagicFlashTexture[];

void MagicStart(s32 targetMask, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleSetLoadTimToVram(g_MagicFlashTexture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 4, MagicAttachLight);
    BattlePlaySoundAtActor(0x6B, caster, 0x40);
}
