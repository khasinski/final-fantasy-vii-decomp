//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_menu.h"
#undef BOX

s32 g_BattleEventWriteIndex = 0;
s32 g_BattleEventReadIndex = 0;
BattleScreenRampSlot* g_BattleScreenRamp = 0;
static s32 g_BattleEventTypes[16];
static s16 g_BattleEventArgs[16][8];

// Adds an event and returns its arguments to fill in.
s16* BattleEventQueuePush(s32 type) {
    s32 index = g_BattleEventWriteIndex;
    s32 next = (index + 1) & 0xF;

    g_BattleEventTypes[index] = type;
    g_BattleEventWriteIndex = next;
    return g_BattleEventArgs[index];
}

// Returns the type of the next event, 0 when there is none.
s32 BattleEventQueuePop(s16** args) {
    s32 type;

    if (g_BattleEventWriteIndex == g_BattleEventReadIndex) {
        *args = g_BattleEventArgs[(g_BattleEventWriteIndex - 1) & 0xF];
        return 0;
    }
    type = g_BattleEventTypes[g_BattleEventReadIndex];
    *args = g_BattleEventArgs[g_BattleEventReadIndex];
    g_BattleEventReadIndex = (g_BattleEventReadIndex + 1) & 0xF;
    return type;
}

void BattleFixedPointRampTick(void) {
    BattleScreenRampSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor].screenRamp;
    s32 level;
    u8 grey;

    if (g_BattlePaused == 0) {
        if (slot->step != 0) {
            level = slot->level + slot->step;
            slot->level = level;
            if (level < 0) {
                slot->id = -1;
                g_BattleScreenRamp = NULL;
                return;
            }
            if (level > 0xFFFF) {
                slot->level = 0xFFFF;
                slot->step = 0;
            }
        }
    }
    grey = ((u8*)&slot->level)[1];
    g_BattlePrim = BattleAddScreenFlash(grey, grey, grey);
}

// The screen turns white over `frames` frames and stays so until BattleFixedPointRampReconfigure.
void BattleFixedPointRampInit(s32 frames) {
    if (g_BattleScreenRamp == NULL) {
        g_BattleScreenRamp = &g_BattleEffectSlots[BattleEffectRegister(BattleFixedPointRampTick)].screenRamp;
        g_BattleScreenRamp->level = 0;
        g_BattleScreenRamp->step = 0x10000 / frames;
    }
}

// Brings the screen back to normal over `frames` frames.
void BattleFixedPointRampReconfigure(s32 frames) {
    if (g_BattleScreenRamp != NULL) {
        g_BattleScreenRamp->step = -g_BattleScreenRamp->level / frames;
    }
}

// Runs the callback of a magic animation for its next target, every FrameStep frames.
void BattleAnimationUpdate(void) {
    MagicAnimationData* slot = &g_BattleEffectSlots[g_BattleEffectCursor].magicAnimation;

    if (g_BattlePaused != 0) {
        return;
    }
    if (slot->FrameCounter == 0) {
        do {
            if (slot->TargetMask < (1 << slot->TargetCursor)) {
                slot->TargetCursor = -1;
                return;
            }
            while (((slot->TargetMask >> slot->TargetCursor) & 1) == 0) {
                slot->TargetCursor = (u16)slot->TargetCursor + 1;
            }
            slot->Callback(slot->TargetCursor, slot->CallbackArg);
            slot->TargetCursor = (u16)slot->TargetCursor + 1;
        } while (slot->FrameStep == 0); // 0 fans out to every target at once
    }
    slot->FrameCounter = (u16)slot->FrameCounter + 1;
    if (slot->FrameCounter >= slot->FrameStep) {
        slot->FrameCounter = 0;
    }
}

void MagicAnimationRegister(s32 targetMask, s32 callbackArg, s32 frameStep, void (*func)(s32, s32)) {
    MagicAnimationData* slot = &g_BattleEffectSlots[BattleEffectRegister(BattleAnimationUpdate)].magicAnimation;
    slot->TargetCursor = 0;
    slot->TargetMask = targetMask;
    slot->CallbackArg = callbackArg;
    slot->FrameStep = frameStep;
    slot->Callback = func;
}

s32 BattleCountSetBits(s32 mask) {
    s32 count;
    s32 i;

    count = 0;
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((mask >> i) & 1) {
            count++;
        }
    }
    return count;
}

SVECTOR* BattleEntityGetCenter(s32 targetMask, SVECTOR* center) {
    s32 minX = 32767;
    s32 minZ = 32767;
    s32 maxX = -32768;
    s32 maxZ = -32768;
    s32 i;
    BattleModelSub* root;

    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        root = MODEL_ROOT(g_BattleModels[i]);
        if ((targetMask >> i) & 1) {
            if (root->trans.vx < minX) {
                minX = root->trans.vx;
            }
            if (root->trans.vx > maxX) {
                maxX = root->trans.vx;
            }
            if (root->trans.vz < minZ) {
                minZ = root->trans.vz;
            }
            if (root->trans.vz > maxZ) {
                maxZ = root->trans.vz;
            }
        }
    }
    center->vx = (minX + maxX) / 2;
    center->vz = (minZ + maxZ) / 2;
    center->vy = 0;
    return center;
}
