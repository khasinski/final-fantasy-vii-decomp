//! PSYQ=3.3 CC1=2.6.3
#include "hakou.h"

#define SWING_FRAMES 30 // the caster swings its sword before the wave leaves

extern s32 g_MagicLastTarget;
extern s32 g_MagicDone;
extern MagicWaveEffect* g_MagicPageTask;
extern MATRIX g_MagicMatrices[8];
extern SVECTOR g_MagicBouncePos;
extern s32 g_MagicTargets;
extern u_long g_MagicTexture[];
extern u8 g_MagicPrims[2][0x10000];

void SysNop(void);

// The wave goes on from the first target to another.
void MagicUpdateBounce(void) {
    SVECTOR unused; // the original reserves this space
    SVECTOR direction;
    MagicWaveEffect* effect = CURRENT_DETACHED;
    MagicWaveEffect* wave;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        wave = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawWave)];
        wave->pos = g_MagicBounceStart;
        BattleGetPartPosition(effect->target, FIRST_BONE(effect->target), &g_MagicBouncePos);
        wave->velocity.vx = (g_MagicBouncePos.vx - wave->pos.vx) / FLIGHT_FRAMES;
        wave->velocity.vy = (g_MagicBouncePos.vy - wave->pos.vy) / FLIGHT_FRAMES;
        wave->velocity.vz = (g_MagicBouncePos.vz - wave->pos.vz) / FLIGHT_FRAMES;
        direction.vx = -wave->velocity.vx;
        direction.vy = -wave->velocity.vy;
        direction.vz = -wave->velocity.vz;
        BattleMatrixFromDirection(&direction, g_MagicNextMatrix);
        wave->matrix = g_MagicNextMatrix++;
    }
    if (effect->frame == FLIGHT_FRAMES) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame == HIT_END) {
        g_MagicDone = 1;
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicWaitForCaster(void) {
    MagicWaveEffect* effect = CURRENT_DETACHED;
    MagicWaveEffect* hit;

    if (g_BattlePaused) {
        return;
    }
    if (++effect->frame == SWING_FRAMES) {
        hit = &g_BattleDetachedSlots[BattleDetachedRegister(MagicUpdateHit)];
        hit->target = effect->target;
        hit->caster = effect->caster;
        effect->startFrame = EFFECT_DONE;
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_BattleModels[effect->caster].rootTrans), 0x173);
    }
}

void MagicBounceTo(s32 target) {
    MagicWaveEffect* effect = &g_BattleDetachedSlots[BattleDetachedRegister(MagicUpdateBounce)];

    effect->target = target;
    effect->caster = g_MagicLastTarget;
}

void MagicFlipPage(void) {
    MagicWaveEffect* effect = CURRENT_DETACHED;

    g_MagicPrimBuffer = g_MagicPrims[effect->frame];
    effect->frame ^= 1;
    if (g_MagicDone == 1 && g_BattleEffectCount == 0) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    MagicWaveEffect* effect;
    s32 target;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicPageTask = &g_BattleDetachedSlots[BattleDetachedRegister(MagicFlipPage)];
    g_MagicDone = 0;
    g_MagicFirst = 1;
    for (target = 0; target < NUM_BATTLE_ACTOR; target++) {
        if ((targets >> target) & 1) {
            break;
        }
    }
    g_MagicLastTarget = target;
    effect = &g_BattleDetachedSlots[BattleDetachedRegister(MagicWaitForCaster)];
    effect->target = target;
    effect->caster = caster;
    g_MagicNextMatrix = g_MagicMatrices;
}

// Goes on to the next target, if there is another one.
void MagicStartAlternate(s32 targets, s32 lastTarget) {
    if ((targets >> lastTarget) & 1) {
        g_MagicDone = 1;
        return;
    }
    g_MagicFirst = 0;
    g_MagicNextMatrix = g_MagicMatrices;
    g_MagicTargets = targets;
    MagicAnimationRegister(targets, g_MagicLastTarget, 0, MagicBounceTo);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_BattleModels[g_MagicLastTarget].rootTrans), 0x1A3);
    SysNop();
}
