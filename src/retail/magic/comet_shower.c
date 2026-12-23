//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

typedef struct {
    s16 startFrame; // in the controller: the next entry of the hit list
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    CVECTOR rotation;
    CVECTOR spin;
    s16 scale;
    s16 shape;
} MagicCometEffect;

typedef struct {
    s16 target;
    s16 pad[7];
    s16 index;
} MagicSequenceEvent;

extern MagicCometEffect g_BattleEffectSlots[];
extern CVECTOR g_BattleStageFarColor;
extern s32 g_MagicCaster;
extern SVECTOR g_MagicCenter;
extern u8 g_BattleTargetSlots[]; // targets in the order they are hit, 255 ends the list

s32 BattleEffectRegister(void (*callback)(void));
void BattleFixedPointRampUpdateInit(s32 level, s32 frames);
void MagicDrawComet(void);
void MagicDrawCrater(void);
void MagicDrawRock(void);
void MagicDrawBurst(void);

// One comet of the shower, from the sky behind the caster down to its own spot.
void MagicUpdateComet(void) {
    MagicCometEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicCometEffect* child;
    VECTOR back;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawComet)];
        child->pos.vx = g_BattleModels[g_MagicCaster].rootTrans.vx +
                        ((rsin(g_BattleModels[g_MagicCaster].rootRot.vy) * 3000) >> 12);
        child->pos.vy = -6000;
        child->pos.vz = g_BattleModels[g_MagicCaster].rootTrans.vz +
                        ((rcos(g_BattleModels[g_MagicCaster].rootRot.vy) * 3000) >> 12);
        back.vx = child->velocity.vx = (effect->pos.vx - child->pos.vx) / 10;
        back.vy = child->velocity.vy = (effect->pos.vy - child->pos.vy) / 10;
        back.vz = child->velocity.vz = (effect->pos.vz - child->pos.vz) / 10;
        VectorNormal(&back, &back);
        child->pos.vx -= (back.vx * 500) >> 12;
        child->pos.vy -= (back.vy * 500) >> 12;
        child->pos.vz -= (back.vz * 500) >> 12;
    }
    if (effect->frame == 9) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCrater)];
        child->pos = effect->pos;
        for (i = 0; i < 5; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRock)];
            child->pos = effect->pos;
            child->pos.vy = 0;
            child->velocity.vx = rand() % 500 - 250;
            child->velocity.vy = -(rand() % 200 + 300);
            child->velocity.vz = rand() % 500 - 250;
            child->spin.r = (rand() & 63) - 32;
            child->spin.g = (rand() & 63) - 32;
            child->spin.b = (rand() & 63) - 32;
            child->scale = rand() % 3584 + 512;
            child->startFrame = 0;
            child->shape = rand() & 1;
        }
    }
    if (effect->frame >= 10 && effect->frame < 25) {
        for (i = 0; i < 1; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
            child->pos.vx = (s16)(effect->pos.vx - 1280) + rand() % 2560;
            child->pos.vy = effect->pos.vy - rand() % 1280;
            child->pos.vz = (s16)(effect->pos.vz - 1280) + rand() % 2560;
        }
    }
    if (effect->frame == 25) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// Darken the stage, drop a comet every ten frames and walk down the hit list.
void MagicUpdateShower(void) {
    MagicCometEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicCometEffect* child;
    MagicSequenceEvent* event;
    s32 frame;
    s32 target;

    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame == 0) {
        BattleFixedPointRampUpdateInit(2048, 8);
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    } else {
        frame -= 8;
        if (frame >= 0) {
            if (frame - 20 >= 0 && ((frame - 20) & 7) == 0) {
                target = g_BattleTargetSlots[effect->startFrame];
                if (target != 255) {
                    event = (MagicSequenceEvent*)BattleEventQueuePush(BATTLE_EVENT_TARGET_SEQUENCE);
                    event->target = target;
                    event->index = effect->startFrame;
                    effect->startFrame++;
                }
            }
            if (frame < 60) {
                if (frame % 10 == 0) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateComet)];
                    child->pos.vx = g_MagicCenter.vx + rand() % 6000 - 3000;
                    child->pos.vy = 0;
                    child->pos.vz = g_MagicCenter.vz + rand() % 6000 - 3000;
                }
            } else {
                effect->startFrame = EFFECT_DONE;
            }
        }
    }
    effect->frame++;
}
