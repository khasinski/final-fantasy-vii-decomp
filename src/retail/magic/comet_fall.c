//! PSYQ=3.3 CC1=2.6.3

#include "comet.h"

#define DARKEN_FRAMES 4
#define BURST_FRAMES 20
#define ROCKS 10

typedef struct {
    s16 target;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    CVECTOR rotation;
    CVECTOR spin;
    s16 scale;
    s16 shape;
} MagicCometEffect;

extern MagicCometEffect g_BattleEffectSlots[];

// The comet falls from behind the caster and strikes the target fifteen frames later.
void MagicUpdateTarget(void) {
    MagicCometEffect* effect = CURRENT_EFFECT;
    MagicCometEffect* child;
    VECTOR back;
    s32 frame;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame == 0) {
        BattleFixedPointRampUpdateInit(2048, DARKEN_FRAMES);
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    }
    frame -= DARKEN_FRAMES;
    if (frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawComet)];
        child->pos.vx = g_BattleModels[g_MagicCaster].rootTrans.vx +
                        ((rsin(g_BattleModels[g_MagicCaster].rootRot.vy) * 2000) >> 12);
        child->pos.vy = -5000;
        child->pos.vz = g_BattleModels[g_MagicCaster].rootTrans.vz +
                        ((rcos(g_BattleModels[g_MagicCaster].rootRot.vy) * 2000) >> 12);
        back.vx = child->velocity.vx = (effect->pos.vx - child->pos.vx) / COMET_FRAMES;
        back.vy = child->velocity.vy = -child->pos.vy / COMET_FRAMES;
        back.vz = child->velocity.vz = (effect->pos.vz - child->pos.vz) / COMET_FRAMES;
        VectorNormal(&back, &back);
        child->pos.vx -= (back.vx * 300) >> 12;
        child->pos.vy -= (back.vy * 300) >> 12;
        child->pos.vz -= (back.vz * 300) >> 12;
        BattleAkaoCommand(AKAO_PLAY_TWO_SOUNDS, AKAO_PAN_CENTER, 0x4C, 0x4D);
    }
    if (frame == COMET_FRAMES) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCrater)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = 0;
        child->pos.vz = effect->pos.vz;
        for (i = 0; i < ROCKS; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRock)];
            child->pos = effect->pos;
            child->pos.vy = 0;
            child->velocity.vx = rand() % 500 - 250;
            child->velocity.vy = -(rand() % 200 + 300);
            child->velocity.vz = rand() % 500 - 250;
            child->spin.r = (rand() & 63) - 32;
            child->spin.g = (rand() & 63) - 32;
            child->spin.b = (rand() & 63) - 32;
            child->scale = rand() % 3072 + 512;
            child->target = 0;
            child->shape = rand() & 1;
        }
        BattleFixedPointRampInit(1);
    }
    if (frame == COMET_FRAMES + 1) {
        BattleFixedPointRampReconfigure(8);
    }
    if (frame == COMET_FRAMES) {
        BattleQueueTargetImpact(effect->target);
    }
    if (frame >= COMET_FRAMES && frame < COMET_FRAMES + BURST_FRAMES) {
        for (i = 0; i < 1; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
            child->pos.vx = (s16)(effect->pos.vx - 1000) + rand() % 2000;
            child->pos.vy = -(rand() % 1000);
            child->pos.vz = (s16)(effect->pos.vz - 1000) + rand() % 2000;
        }
    }
    if (frame == COMET_FRAMES + BURST_FRAMES) {
        effect->target = EFFECT_DONE;
    }
    effect->frame++;
}
