//! PSYQ=3.3 CC1=2.6.3
#include "mod.h"

extern SVECTOR g_MagicTrail[TRAIL_LENGTH];

void MagicUpdate(void) {
    SVECTOR offset;
    MagicSerpentEffect* effect = CURRENT_EFFECT;
    MagicSerpentEffect* child;
    SVECTOR* point;
    s16 angle;
    s16 distance;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 10) {
        angle = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSerpent)];
        child->pos.vx = effect->pos.vx - ((rsin(angle) * 4800) >> 12);
        child->pos.vz = effect->pos.vz - ((rcos(angle) * 4800) >> 12);
        child->pos.vy = -1200;
        for (i = 0; i < TRAIL_LENGTH; i++) {
            point = &g_MagicTrail[i];
            point->vx = child->pos.vx;
            point->vy = child->pos.vy;
            point->vz = child->pos.vz;
        }
        offset.vx = effect->velocity.vx - child->pos.vx;
        offset.vz = effect->velocity.vz - child->pos.vz;
        distance = SquareRoot0(offset.vx * offset.vx + offset.vz * offset.vz);
        child->radius = 0;
        child->step = distance / 200;
        child->velocity.vx = (rsin(angle) * 200) >> 12;
        child->velocity.vz = (rcos(angle) * 200) >> 12;
        child->velocity.vy = 1000 / distance;
        effect->step = child->step + 10;
    }
    if (effect->frame == 34) {
        g_AkaoCmd.opcode = 0x28;
        g_AkaoCmd.params[0] = BattlePositionToStereoPan(&effect->pos);
        g_AkaoCmd.params[1] = 0x69;
        AkaoExec();
    }
    if (effect->frame == effect->step) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShadow)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vy = effect->velocity.vy;
        child->pos.vz = effect->velocity.vz;
        child->radius = 0;
        for (i = 0; i < RING_COUNT; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
            child->pos.vx = effect->velocity.vx;
            child->pos.vy = effect->velocity.vy;
            child->pos.vz = effect->velocity.vz;
            child->type = rand() % 2;
            child->step = rand() % 4;
            child->radius = 0;
            child->angle = i * 0x80;
        }
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0x10;
        BattleFixedPointRampUpdateInit(0x1000, 10);
        g_AkaoCmd.opcode = 0x29;
        g_AkaoCmd.params[0] = BattlePositionToStereoPan(&effect->velocity);
        g_AkaoCmd.params[1] = 0x241;
        AkaoExec();
    }
    if (effect->frame == effect->step + 20) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame == effect->step + 40) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePuffs)];
        BattleGetPartPosition(effect->caster, g_BattleModels[effect->caster].boneIndices[0], &child->pos);
        child->type = 0;
        g_AkaoCmd.opcode = 0x28;
        g_AkaoCmd.params[0] = BattlePositionToStereoPan(&effect->pos);
        g_AkaoCmd.params[1] = 0x1F;
        AkaoExec();
    }
    if (effect->frame == effect->step + 60) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePuffs)];
        BattleGetPartPosition(effect->caster, g_BattleModels[effect->caster].boneIndices[0], &child->pos);
        child->type = 1;
        g_AkaoCmd.opcode = 0x28;
        g_AkaoCmd.params[0] = BattlePositionToStereoPan(&effect->pos);
        g_AkaoCmd.params[1] = 8;
        AkaoExec();
    }
    effect->frame++;
    if (effect->frame == effect->step + 90) {
        BattleFixedPointRampUpdateInit(0, 10);
        effect->startFrame = EFFECT_DONE;
    }
}
