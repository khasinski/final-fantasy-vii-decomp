//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>

// Card, weapon and status effects share the initial target selection.
s32 BattleEffectRegister(void (*callback)(void));
void MagicSelectPage(void);
void MagicBeginAnimation(void);
extern u8 g_BattleEffectSlots[][32];
extern s32* g_MagicPageTask;
#ifndef MAGIC_WEAPON
extern u_long g_MagicTexture[];
#endif
extern s32 g_MagicTargetMask;
extern s32 g_MagicFirstTarget;
extern s32 g_MagicCaster;

void MagicStart(s32 targetMask, s32 caster) {
    s32 i;
    s32 count;

    g_MagicPageTask = (s32*)g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
#ifndef MAGIC_WEAPON
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
#endif
    g_MagicTargetMask = targetMask;
    for (count = i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((targetMask >> i) & 1) {
            if (++count == 1) {
                g_MagicFirstTarget = i;
            }
        }
    }
    g_MagicCaster = caster;
    BattleEffectRegister(MagicBeginAnimation);
}
