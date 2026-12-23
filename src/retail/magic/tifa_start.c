//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad04[8];
    s16 target;
    s16 variant;
    s16 trail;
    s16 pad1A[3];
} TifaStartEffect;

extern TifaStartEffect g_BattleEffectSlots[];
extern u8 g_BattleMenuLocked;
extern s32* g_MagicFlipSlot;
extern s32 g_MagicTargetMask;

s32 MagicTifaFirstTarget(s32 mask);
void MagicTifaFlipPage(void);
void MagicUpdateBeatRush(void);
void MagicUpdateSomersault(void);
void MagicTifaWaterkick(void);
void MagicTifaMeteodrive(void);
void MagicTifaDolphinBlow(void);
void MagicTifaMeteorStrike(void);
void MagicTifaFinalHeaven(void);

// Starts one of the seven limit breaks.
void MagicStartVariant(s32 targetMask, s32 caster, s32 variant) {
    TifaStartEffect* effect;

    g_MagicFlipSlot = (s32*)&g_BattleEffectSlots[BattleEffectRegister(MagicTifaFlipPage)];
    switch (variant) {
    case 0:
        break;
    case 1:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBeatRush)];
        break;
    case 2:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSomersault)];
        break;
    case 3:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicTifaWaterkick)];
        break;
    case 4:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicTifaMeteodrive)];
        break;
    case 5:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicTifaDolphinBlow)];
        break;
    case 6:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicTifaMeteorStrike)];
        break;
    case 7:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicTifaFinalHeaven)];
        g_BattleMenuLocked = 1;
        break;
    }
    effect->target = MagicTifaFirstTarget(targetMask);
    effect->variant = variant;
    effect->trail = 0;
    g_MagicTargetMask = targetMask;
    g_MagicCaster = caster;
    g_MagicNextTrail = 0;
}
