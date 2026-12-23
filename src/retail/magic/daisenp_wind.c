//! PSYQ=3.3 CC1=2.6.3
#include "daisenp.h"

extern s32 g_MagicWandering;
extern s32 g_MagicTargets;
extern s32 g_MagicNextDust;
extern SVECTOR g_MagicDust[DUST_COUNT];
extern SVECTOR g_MagicWindPos;
extern SVECTOR g_MagicPathPos;
extern VECTOR g_MagicPathSide;
extern VECTOR g_MagicPathStep;

// Whirls up dust and puffs, darkens the stage and sways along the path when it has several targets.
void MagicUpdateWind(void) {
    MagicWindEffect* effect;
    MagicWindEffect* child;
    s32 dust;
    s32 count;
    s32 level;
    s32 i;
    s32 size;
    s32 angle;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame >= 2 && effect->frame < 45) {
        dust = g_MagicNextDust;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
        count = DUST_PER_FRAME;
        child->first = dust;
        if (g_MagicWandering) {
            count = DUST_PER_FRAME + 1;
        }
        for (i = 0; i < count; i++) {
            size = rand() % 4096 + 0x800;
            g_MagicDust[dust].vx = effect->pos.vx + rand() % effect->radius - effect->size;
            g_MagicDust[dust].vy = 0;
            g_MagicDust[dust].vz = effect->pos.vz + rand() % effect->radius - effect->size;
            g_MagicDust[dust].pad = (effect->rise * size) >> 12;
            if (++dust >= DUST_COUNT) {
                dust = 0;
            }
        }
        g_MagicNextDust = dust;
    }
    if (effect->frame >= 5 && effect->frame < 50) {
        for (i = 0; i < 3; i++) {
            size = rand() % 2560 + 0xC00;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
            child->pos = effect->pos;
            angle = (i + g_MagicNextDust) & 0xFFF;
            child->angle = angle << 6;
            child->spin = rand() % 28 + 32;
            child->size = (effect->rise * size) >> 12;
            if (g_MagicWandering) {
                child->radius = rand() % 110 + 32;
                child->rise = -(rand() % 220 + 400);
                child->growth = rand() % 80 + 100;
            } else {
                child->radius = rand() % 180 + 48;
                child->rise = -(rand() % 260 + 500);
                child->growth = rand() % 100 + 120;
            }
        }
    }
    if (effect->frame < 8) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        level = effect->frame << 8;
    } else if (effect->frame < 48) {
        level = 0x800;
    } else {
        level = 0x800 - (effect->frame - 48) * 0xAA;
    }
    if (effect->frame == 55) {
        for (i = 0; i < 10; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 60) {
        level = 0;
        effect->startFrame = EFFECT_DONE;
    }
    g_BattleStageFade = level;
    if (g_MagicWandering) {
        g_MagicPathPos.vx += g_MagicPathStep.vx;
        g_MagicPathPos.vy = 0;
        g_MagicPathPos.vz += g_MagicPathStep.vz;
        i = rsin(effect->angle); // not a variable of its own: that changes the registers
        dust = effect->first * 8;
        size = (dust * i) >> 12;
        effect->angle += effect->spin;
        effect->pos.vx = ((size * g_MagicPathSide.vx) >> 12) + g_MagicPathPos.vx;
        effect->pos.vy = 0;
        effect->pos.vz = ((size * g_MagicPathSide.vz) >> 12) + g_MagicPathPos.vz;
    }
    g_MagicWindPos = effect->pos;
    effect->frame++;
}
