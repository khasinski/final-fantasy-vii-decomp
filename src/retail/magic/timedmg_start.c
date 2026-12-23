//! PSYQ=3.3 CC1=2.6.3
#include "timedmg.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 pad14[6];
} TimeDmgMainEffect;

extern TimeDmgMainEffect g_BattleEffectSlots[];

// Darkens the stage, starts the clock and the ripples and hits the target when the clock begins to disappear.
void MagicUpdateTimeDmg(void) {
    TimeDmgMainEffect* effect = CURRENT_EFFECT;
    TimeDmgMainEffect* child;
    s32 i;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            BattleFixedPointRampUpdateInit(0x400, 4);
            g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        }
        if (effect->frame == 4) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRipple)];
            child->pos = effect->pos;
            for (i = 0; i < 4; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawClockRing)];
                child->startFrame = 0;
                child->rot.vx = child->rot.vy = 0;
                child->rot.vz = i * 0x200;
                child->pos = effect->pos;
            }
            BattleEffectRegister(MagicDrawClockHands);
            BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x181);
        }
        if (effect->frame == 39) {
            BattleQueueTargetImpact(effect->startFrame);
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

// Follows the target on the screen and gives the other buffer for the primitives; ends as the last effect.
void MagicFlipTimeDmgPage(void) {
    TimeDmgMainEffect* effect = CURRENT_EFFECT;

    MagicProjectClamped(&effect->pos, &g_MagicScreenPos);
    g_MagicPrim = g_MagicPrimBuf[effect->frame];
    effect->frame ^= 1;
    if (g_BattleEffectCount < 2) {
        BattleFixedPointRampUpdateInit(0, 4);
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targetMask, s32 caster) {
    SVECTOR pos;
    s32 i;
    TimeDmgMainEffect* child;

    BattleSetLoadTimToVram(g_MagicTimData, 0, 0, 0);
    g_MagicTargetMask = targetMask;
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((targetMask >> i) & 1) {
            BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &pos);
            break;
        }
    }
    MagicInitRippleMesh();
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicFlipTimeDmgPage)];
    child->pos = pos;
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateTimeDmg)];
    child->startFrame = i;
    child->pos = pos;
}
