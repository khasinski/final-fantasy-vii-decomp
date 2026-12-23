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

void BattleEnqueueLoadImage(RECT* rect, u_long* ptr);

// Keeps the battle waiting until the part of the scene with this flag is over.
void MagicWaitScenePart(void) {
    SatanWaitEffect* slot = CURRENT_EFFECT;

    if (slot->mask & g_MagicFlags) {
        slot->state = EFFECT_DONE;
    }
}

void MagicFlipSatanPage(void) {
    g_MagicPrim = (g_dbIndex == 0) ? g_MagicPrimBuf0 : g_MagicPrimBuf1;
    if (g_MagicFlags < 0) { // SCENE_DONE
        *(s32*)g_MagicFlipSlot = -1;
    }
}

// The first part: the ground is prepared and rises as a face, until its eyes light everything up.
void MagicStartSatan(s32 targetMask, s32 casterIndex) {
    g_MagicFlipSlot = &g_BattleDetachedSlots[BattleDetachedRegister(MagicFlipSatanPage)];
    BattleSetLoadTimToVram(g_MagicTimData, 3, 0x80, 0);
    BattleEnqueueLoadImage(&g_MagicLoadRect, g_MagicLoadData);
    g_BattleEffectSlots[BattleEffectRegister(MagicWaitScenePart)].mask = SCENE_FIRST_PART;
    BattleEffectRegister(MagicInitSatanScene);
    g_MagicTargetMask = targetMask;
    g_MagicCasterIndex = casterIndex;
    g_MagicFlags = 0;
    g_BattleMenuLocked = 1;
}

// The second part: goes on where the first one has stopped.
void MagicStartSatanAlt(s32 targetMask, s32 casterIndex) {
    g_BattleEffectSlots[BattleEffectRegister(MagicWaitScenePart)].mask = SCENE_SECOND_PART;
    g_MagicFlags &= ~SCENE_FLASHED;
    if (targetMask == (1 << casterIndex)) {
        g_MagicFlags |= SCENE_ON_CASTER;
    }
    g_MagicTargetMask = targetMask;
    g_MagicCasterIndex = casterIndex;
}
