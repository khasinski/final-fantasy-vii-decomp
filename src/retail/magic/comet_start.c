//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>

extern s32 g_MagicCaster;
extern u_long g_MagicTexture[];
extern u8 g_BattleEffectOnlyAction; // the texture is already loaded

s32 BattleEffectRegister(void (*callback)(void));
void MagicAnimationRegister(s32 targetMask, s32 caster, s32 delay, void (*attach)(s32, s32));
void MagicFlipPage(void);
void MagicAttachTarget(s32 target, s32 caster);

void MagicStart(s32 targetMask, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    g_MagicCaster = caster;
    if (!g_BattleEffectOnlyAction) {
        BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    }
    MagicAnimationRegister(targetMask, caster, 0, MagicAttachTarget);
}
