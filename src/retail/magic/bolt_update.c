//! PSYQ=3.3 CC1=2.6.3

#include "bolt.h"

// Darken the stage, strike the target and throw rocks, sparkles and sparks around it.
void MagicUpdateBolt(void) {
    MagicBoltEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicBoltEffect* child;
    MagicRockEffect* rock;
    SVECTOR pos;
    s32 frame;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        BattleFixedPointRampUpdateInit(0x800, 4);
        g_BattleStageFarColor.r = 0;
        g_BattleStageFarColor.g = 0;
        g_BattleStageFarColor.b = 0;
    }
    frame = effect->frame - 4;
    if (frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBolt)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = 0;
        child->pos.vz = effect->pos.vz;
        child->depthBias = -g_BattleModels[effect->target].collisionRadius;
    }
    if (frame == 4) {
        BattleQueueTargetImpact(effect->target);
    }
    if (frame == 2) {
        for (i = 0; i < 10; i++) {
            rock = (MagicRockEffect*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawRock)];
            rock->pos.vx = effect->pos.vx;
            rock->pos.vy = 0;
            rock->pos.vz = effect->pos.vz;
            rock->velocity.vx = rand() % 200 - 100;
            rock->velocity.vy = -(rand() % 200 + 200);
            rock->velocity.vz = rand() % 200 - 100;
            rock->spin[0] = rand() % 40 - 20;
            rock->spin[1] = rand() % 20 - 10;
            rock->spin[2] = rand() % 10 - 5;
            rock->scale = rand() % 0x1E00 + 0x200;
            rock->bounces = 0;
        }
    }
    if (frame >= 0 && frame < 16) {
        for (i = 0; i < 3; i++) {
            pos.vx = effect->pos.vx + rand() % 1600 - 800;
            pos.vy = 0;
            pos.vz = effect->pos.vz + rand() % 1600 - 800;
            BattleSpawnSparkleEffect(&pos, 0x3000, 0x3000);
        }
    }
    if (frame >= 1 && frame < 16) {
        for (i = 0; i < 1; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBoltSpark)];
            child->pos.vx = effect->pos.vx + rand() % 2000 - 1000;
            child->pos.vy = effect->pos.vy + rand() % 2000 - 1000;
            child->pos.vz = effect->pos.vz + rand() % 2000 - 1000;
        }
    }
    if (frame == 2) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBoltRing)];
        child->pos = effect->pos;
        child->rotation.vx = child->rotation.vy = child->rotation.vz = 0;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBoltGround)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = 0;
        child->pos.vz = effect->pos.vz;
    }
    if (frame == 30) {
        BattleFixedPointRampUpdateInit(0, 4);
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
