//! PSYQ=3.3 CC1=2.6.3
#include "timedmg.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 pad14[6];
} TimeDmgMainEffect;

extern TimeDmgMainEffect g_BattleEffectSlots[];
extern CVECTOR g_BattleStageFarColor;
extern s16 g_BattleEffectCount;

extern void BattleFixedPointRampUpdateInit(s32 target, s32 frames);
extern s32 BattlePositionToStereoPan(SVECTOR* pos);

void MagicTickTimeDmg(void) {
    TimeDmgMainEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    TimeDmgMainEffect* child;
    s32 i;

    if (!g_BattlePaused) {
        if (slot->frame == 0) {
            BattleFixedPointRampUpdateInit(0x400, 4);
            g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        }
        if (slot->frame == 4) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicTickRipple)];
            child->pos = slot->pos;
            for (i = 0; i < 4; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawClockRing)];
                child->state = 0;
                child->rot.vx = child->rot.vy = 0;
                child->rot.vz = i * 0x200;
                child->pos = slot->pos;
            }
            BattleEffectRegister(MagicDrawClockHands);
            BattleAkaoCommand(0x20, BattlePositionToStereoPan(&slot->pos), 0x181);
        }
        if (slot->frame == 39) {
            BattleQueueTargetImpact(slot->state);
            slot->state = -1;
        }
        slot->frame++;
    }
}

void MagicFlipTimeDmgPage(void) {
    TimeDmgMainEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    MagicProjectClamped(&slot->pos, &g_MagicScreenPos);
    g_MagicPrim = g_MagicPrimBuf[slot->frame];
    slot->frame ^= 1;
    if (g_BattleEffectCount < 2) {
        BattleFixedPointRampUpdateInit(0, 4);
        slot->state = -1;
    }
}

void MagicStartTimeDmg(s32 targetMask, s32 caster) {
    SVECTOR pos;
    s32 i;
    TimeDmgMainEffect* child;

    BattleSetLoadTimToVram(g_MagicTimData, 0, 0, 0);
    g_MagicTargetMask = targetMask;
    for (i = 0; i < 10; i++) {
        if ((targetMask >> i) & 1) {
            BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &pos);
            break;
        }
    }
    MagicInitRippleMesh();
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicFlipTimeDmgPage)];
    child->pos = pos;
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicTickTimeDmg)];
    child->state = i;
    child->pos = pos;
}
