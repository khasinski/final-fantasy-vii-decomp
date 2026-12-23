//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

extern s32 g_MagicTargets;
extern SVECTOR g_MagicCenter;
extern u_long g_MagicTexture[];
extern u8 g_BattleEffectOnlyAction;

s32 BattleEffectRegister(void (*callback)(void));
void MagicFlipPage(void);
void MagicUpdate(void);

void MagicStart(s32 targets) {
    if (!g_BattleEffectOnlyAction) {
        BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    }
    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &g_MagicCenter);
    g_MagicCenter.vy -= 1000;
    BattleEffectRegister(MagicUpdate);
    BattleAkaoCommand(0x20, BattleEntityGetStereoPan(targets), 0x93);
}
