//! PSYQ=3.3 CC1=2.6.3
#include "white_fang.h"

extern s16 g_MagicRingWidths[5];

// Flash on both claws, then a burst with splinters and rings on either side of the target.
void MagicUpdateFang(void) {
    MagicFangEffect* effect = CURRENT_EFFECT;
    MagicFangEffect* child;
    SVECTOR pos;
    SVECTOR rotation; // unused, like `matrix`: left over, MagicUpdateFlames in kaen2_ball.c throws flames with them
    MATRIX matrix;
    s32 angle;
    s16 side;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        angle = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlast)];
        BattleGetPartPosition(effect->caster, g_BattleModels[effect->caster].boneIndices[11], &child->pos);
        child->velocity.vx = 0;
        child->velocity.vy = angle + 0x400;
        child->velocity.vz = -0x200;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlast)];
        BattleGetPartPosition(effect->caster, g_BattleModels[effect->caster].boneIndices[12], &child->pos);
        child->velocity.vx = 0;
        child->velocity.vy = angle + 0x400;
        child->velocity.vz = -0x200;
    }
    if (effect->frame == 20) {
        for (side = 0; side < 2; side++) {
            pos.vx = effect->velocity.vx + ((rcos(side * 0x800 + 0x200) * 800) >> 12);
            pos.vy = effect->velocity.vy;
            pos.vz = effect->velocity.vz + ((rsin(side * 0x800 + 0x200) * 800) >> 12);
            for (i = 0; i < 24; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShard)];
                child->pos.vx = pos.vx + rand() % 400 - 200;
                child->pos.vz = pos.vz + rand() % 400 - 200;
                child->pos.vy = 0;
                MagicRandomOffset(-300, 50, &child->velocity);
                child->picture = rand() % 9;
            }
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
            child->pos.vx = pos.vx;
            child->pos.vy = 0;
            child->pos.vz = pos.vz;
            for (i = 0; i < 5; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
                child->pos.vx = pos.vx;
                child->pos.vy = pos.vy;
                child->pos.vz = pos.vz;
                child->pos.vy = (i - 4) * 80;
                child->width = g_MagicRingWidths[i];
                child->velocity.vy = (i - 4) * 10;
                child->angle = rand() % 0x1000;
            }
        }
        BattlePlaySoundAtActor(0xFA, effect->target, 0);
    }
    if (effect->frame == 35) {
        BattleQueueTargetImpact(effect->target);
    }
    if (++effect->frame == 45) {
        effect->startFrame = EFFECT_DONE;
    }
}
