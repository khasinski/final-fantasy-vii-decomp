//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>

typedef struct {
    s16 startFrame;
    s16 frame;
    u8 pad[28];
} MagicCometEffect;

extern MagicCometEffect g_BattleEffectSlots[];
extern s32 g_MagicCaster;
extern s32 g_MagicTargets;
extern SVECTOR g_MagicCenter;
extern u_long g_MagicTexture[];
extern u8 g_BattleEffectOnlyAction; // the texture is already loaded

s32 BattleEffectRegister(void (*callback)(void));
s32 BattleEntityGetStereoPan(s32 targetMask);
void MagicFlipPage(void);
void MagicUpdateShower(void);

void MagicStart(s32 targetMask, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targetMask;
    g_MagicCaster = caster;
    BattleEntityGetCenter(targetMask, &g_MagicCenter);
    if (!g_BattleEffectOnlyAction) {
        BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    }
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdateShower)].startFrame = 0;
    BattleAkaoCommand(0x21, BattleEntityGetStereoPan(targetMask), 0x94, 0x19C);
}
