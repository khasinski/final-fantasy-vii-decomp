//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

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
extern CVECTOR g_BattleStageFarColor;
extern s32 g_MagicCaster;

s32 BattleEffectRegister(void (*callback)(void));
void BattleFixedPointRampInit(s32 frames);
void BattleFixedPointRampReconfigure(s32 frames);
void BattleFixedPointRampUpdateInit(s32 level, s32 frames);
void BattleQueueTargetImpact(u32 target);
void MagicDrawComet(void);
void MagicDrawCrater(void);
void MagicDrawRock(void);
void MagicDrawBurst(void);

// The comet falls from behind the caster and strikes the target fifteen frames later.
void MagicUpdateTarget(void) {
    MagicCometEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicCometEffect* child;
    VECTOR back;
    s32 frame;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame == 0) {
        BattleFixedPointRampUpdateInit(2048, 4);
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    }
    frame -= 4;
    if (frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawComet)];
        child->pos.vx = g_BattleModels[g_MagicCaster].rootTrans.vx +
                        ((rsin(g_BattleModels[g_MagicCaster].rootRot.vy) * 2000) >> 12);
        child->pos.vy = -5000;
        child->pos.vz = g_BattleModels[g_MagicCaster].rootTrans.vz +
                        ((rcos(g_BattleModels[g_MagicCaster].rootRot.vy) * 2000) >> 12);
        back.vx = child->velocity.vx = (effect->pos.vx - child->pos.vx) / 15;
        back.vy = child->velocity.vy = -child->pos.vy / 15;
        back.vz = child->velocity.vz = (effect->pos.vz - child->pos.vz) / 15;
        VectorNormal(&back, &back);
        child->pos.vx -= (back.vx * 300) >> 12;
        child->pos.vy -= (back.vy * 300) >> 12;
        child->pos.vz -= (back.vz * 300) >> 12;
        BattleAkaoCommand(0x21, 0x40, 0x4C, 0x4D);
    }
    if (frame == 15) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCrater)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = 0;
        child->pos.vz = effect->pos.vz;
        for (i = 0; i < 10; i++) {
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
    if (frame == 16) {
        BattleFixedPointRampReconfigure(8);
    }
    if (frame == 15) {
        BattleQueueTargetImpact(effect->target);
    }
    if (frame >= 15 && frame < 35) {
        for (i = 0; i < 1; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
            child->pos.vx = (s16)(effect->pos.vx - 1000) + rand() % 2000;
            child->pos.vy = -(rand() % 1000);
            child->pos.vz = (s16)(effect->pos.vz - 1000) + rand() % 2000;
        }
    }
    if (frame == 35) {
        effect->target = EFFECT_DONE;
    }
    effect->frame++;
}
