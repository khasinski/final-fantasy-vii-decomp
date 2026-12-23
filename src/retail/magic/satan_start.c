//! PSYQ=3.3 CC1=2.6.3
#include "satan.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[8];
    s16 mask;
    s16 pad16[5];
} SatanWaitEffect;

extern SatanWaitEffect g_BattleEffectSlots[];
extern SatanWaitEffect g_BattleDetachedSlots[];
extern RECT g_MagicLoadRect;
extern u_long g_MagicLoadData[];

extern void BattleEnqueueLoadImage(RECT* rect, u_long* ptr);
extern s32 BattleDetachedRegister(void (*func)(void));

void MagicWaitSatanFlag(void) {
    SatanWaitEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    if (slot->mask & g_MagicFlags) {
        slot->state = -1;
    }
}

void MagicFlipSatanPage(void) {
    g_MagicPrim = (g_dbIndex == 0) ? g_MagicPrimBuf0 : g_MagicPrimBuf1;
    if (g_MagicFlags < 0) {
        *(s32*)g_MagicFlipSlot = -1;
    }
}

void MagicStartSatan(s32 targetMask, s32 casterIndex) {
    g_MagicFlipSlot = &g_BattleDetachedSlots[BattleDetachedRegister(MagicFlipSatanPage)];
    BattleSetLoadTimToVram(g_MagicTimData, 3, 0x80, 0);
    BattleEnqueueLoadImage(&g_MagicLoadRect, g_MagicLoadData);
    g_BattleEffectSlots[BattleEffectRegister(MagicWaitSatanFlag)].mask = 0x40;
    BattleEffectRegister(MagicInitSatanScene);
    g_MagicTargetMask = targetMask;
    g_MagicCasterIndex = casterIndex;
    g_MagicFlags = 0;
    g_BattleMenuLocked = 1;
}

void MagicStartSatanAlt(s32 targetMask, s32 casterIndex) {
    g_BattleEffectSlots[BattleEffectRegister(MagicWaitSatanFlag)].mask = 0x80;
    g_MagicFlags &= ~0x40000000;
    if (targetMask == (1 << casterIndex)) {
        g_MagicFlags |= 0x20000000;
    }
    g_MagicTargetMask = targetMask;
    g_MagicCasterIndex = casterIndex;
}
