//! PSYQ=3.3 CC1=2.6.3
#include "goblinp.h"

// Stars for seven frames, then three bursts of sparks and the hit.
void MagicUpdatePunch(void) {
    VECTOR direction;
    VECTOR base;
    s32 i; // or a size
    s32 index; // or a random scale
    s32 sum;
    s32 speed;
    MagicPunchEffect* effect;
    MagicPunchEffect* child;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame >= 1 && effect->frame < 8) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStar)];
        child->pos.vx = effect->pos.vx + rand() % effect->spread - effect->size;
        child->pos.vy = effect->pos.vy - rand() % effect->height + effect->lift;
        child->pos.vz = effect->pos.vz + rand() % effect->spread - effect->size;
        i = (effect->size << 12) / 400;
        index = rand() % 4096 + 0x800;
        child->size = (i * index) >> 12;
        child->kind = effect->frame;
    }
    if (effect->frame >= 8 && effect->frame < 11) {
        if (effect->frame == 9) {
            BattleFixedPointRampInit(1);
        }
        if (effect->frame == 10) {
            BattleFixedPointRampReconfigure(4);
        }
        index = g_MagicSparkCount;
        g_BattleEffectSlots[BattleEffectRegister(MagicDrawSparks)].kind = index;
        base.vx = rand() % effect->spread - effect->size;
        base.vy = rand() % effect->spread - effect->size;
        base.vz = rand() % effect->spread - effect->size;
        for (i = 0; i < SPARKS_PER_BURST; i++) {
            g_MagicSparks[index].pos = effect->pos;
            direction.vx = rand() % effect->spread - effect->size + base.vx;
            direction.vy = rand() % effect->spread - effect->size + base.vy;
            direction.vz = rand() % effect->spread - effect->size + base.vz;
            VectorNormal(&direction, &direction);
            sum = direction.vx + direction.vy + direction.vz;
            speed = effect->speed + (sum & 0x1F);
            g_MagicSparks[index].tail.vx = (speed * direction.vx) >> 12;
            g_MagicSparks[index].tail.vy = (speed * direction.vy) >> 12;
            g_MagicSparks[index].tail.vz = (speed * direction.vz) >> 12;
            speed = sum < 0 ? effect->acceleration >> 1 : 0;
            speed += effect->acceleration + (sum & 0xF) + (direction.vx & 0xF);
            g_MagicSparks[index].velocity.vx = (speed * direction.vx) >> 12;
            g_MagicSparks[index].velocity.vy = (speed * direction.vy) >> 12;
            g_MagicSparks[index].velocity.vz = (speed * direction.vz) >> 12;
            // The original mixes up the axes here.
            g_MagicSparks[index].pos.vx += g_MagicSparks[index].tail.vy;
            g_MagicSparks[index].pos.vy += g_MagicSparks[index].velocity.vz;
            g_MagicSparks[index].pos.vz += g_MagicSparks[index].tail.vx;
            if (++index >= SPARK_COUNT) {
                index = 0;
            }
        }
        g_MagicSparkCount = index;
    }
    if (effect->frame == 9) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHit)];
        child->pos = effect->pos;
        child->size = (effect->size << 12) / 350;
        if (effect->frame == 9) {
            BattleQueueTargetImpact(g_MagicTarget);
        }
    }
    if (effect->frame >= 24) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
