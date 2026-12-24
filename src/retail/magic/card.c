//! PSYQ=3.3 CC1=2.6.3

#include "effect.h"

void MagicBeginAnimation(void);
extern u8 g_BattleEffectSlots[][32];
extern s32* g_MagicPageTask;
extern s32 g_MagicTargetMask;
extern s32 g_MagicFirstTarget;
extern s32 g_MagicCaster;

// Notes the caster and the first target; MagicBeginAnimation of the effect goes on from there. Not only for the cards:
// weapon_start.c is the same for the thrown weapons, which have no texture to load here.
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
