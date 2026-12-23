//! PSYQ=3.3 CC1=2.6.3
#include "geki2.h"

#define TARGET_COUNT 10
#define IS_TARGET(slot) ((g_MagicTargets >> (slot)) & 1)

extern MagicQuakeEffect g_BattleDetachedSlots[];
extern s16 g_MagicTargets;

void MagicDrawDome(void);
void MagicDrawDust(void);
void MagicDrawImpactExact(void);
void MagicDrawRing(void);
void MagicDrawFocus(void);
void MagicDrawCrack(void);
void MagicDrawSwirl(void);
void MagicDrawStone(void);
void MagicDrawDebris(void);
void MagicDrawShockwave(void);
void MagicRandomOffset(s16 length, s16 spread, SVECTOR* offset);

void MagicUpdateQuake(void) {
    MagicQuakeEffect* effect = CURRENT_EFFECT;
    MagicQuakeEffect* child;
    SVECTOR unused[5];
    s16 stoneRadius;
    s16 radius;
    s16 angle;
    s16 i;
    s16 j;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame < 5 && effect->frame % 2 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFocus)];
        child->pos.vx = 0;
        child->pos.vy = -800;
        child->pos.vz = 0;
    }
    if (effect->frame == 5) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDome)];
        child->pos.vx = 0;
        child->pos.vy = 0;
        child->pos.vz = 0;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCrack)];
        child->pos.vx = 0;
        child->pos.vy = 0;
        child->pos.vz = 0;
    }
    if ((u16)effect->frame >= 5 && (u16)effect->frame < 20 && effect->frame % 5 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->pos.vx = 0;
        child->pos.vy = 0;
        child->pos.vz = 0;
    }
    if ((u16)effect->frame >= 5 && (u16)effect->frame < 20) {
        stoneRadius = effect->frame * 360;
        radius = effect->frame * 360;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSwirl)];
        angle = rand() % 4096;
        child->pos.vx = (rcos(angle) * stoneRadius) >> 12;
        child->pos.vz = (rsin(angle) * stoneRadius) >> 12;
        child->pos.vy = 0;
        child->kind = rand() % 4;
        child->angle = rand() % 4096;
        child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawStone)];
        for (i = 0; i < 2; i++) {
            angle = rand() % 4096;
            child->pos.vx = (rcos(angle) * stoneRadius) >> 12;
            child->pos.vz = (rsin(angle) * stoneRadius) >> 12;
            child->pos.vy = 0;
            child->kind = rand() % 6;
        }
        for (i = 0; i < 4; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
            angle = rand() % 4096;
            child->pos.vx = (rcos(angle) * radius) >> 12;
            child->pos.vz = (rsin(angle) * radius) >> 12;
            child->pos.vy = 0;
        }
        g_BattleCameraTarget.vy += 32 - effect->frame % 2 * 64;
    }
    if (effect->frame == 25) {
        for (i = 0; i < TARGET_COUNT; i++) {
            if (IS_TARGET(i)) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShockwave)];
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                child->pos.vy = 0;
                for (j = 0; j < 8; j++) {
                    child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawDebris)];
                    BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                    MagicRandomOffset(-200, 100, &child->velocity);
                    child->kind = rand() % 6;
                }
            }
        }
        BattlePlaySoundAtActor(0xFA, effect->target, 0x40);
    }
    if (effect->frame >= 26 && effect->frame < 33) {
        for (i = 0; i < TARGET_COUNT; i++) {
            if (IS_TARGET(i)) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpactExact)];
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                child->pos.vx += rand() % 1200 - 600;
                child->pos.vy += -rand() % 500;
                child->pos.vz += rand() % 1200 - 600;
            }
        }
    }
    if (effect->frame >= 34 && effect->frame < 43) {
        for (i = 0; i < TARGET_COUNT; i++) {
            if (IS_TARGET(i)) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                child->pos.vx += rand() % 1200 - 600;
                child->pos.vy += rand() % 1200 - 600;
                child->pos.vz += rand() % 1200 - 600;
            }
        }
    }
    if (effect->frame == 35) {
        for (i = 0; i < TARGET_COUNT; i++) {
            if (IS_TARGET(i)) {
                BattleQueueTargetImpact(i);
            }
        }
        BattleFixedPointRampUpdateInit(0, 16);
    }
    if (++effect->frame == 55) {
        effect->startFrame = EFFECT_DONE;
    }
}
