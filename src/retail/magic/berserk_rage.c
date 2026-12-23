//! PSYQ=3.3 CC1=2.6.3
#include "berserk.h"

void MagicUpdateRage(void) {
    MagicBerserkEffect* effect = CURRENT_EFFECT;
    MagicBerserkEffect* child;
    s32 angle;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlame)];
        child->pos = effect->pos;
        child->pos.vy = 0;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFace)];
        child->pos = effect->pos;
        child->depth = -g_BattleModels[effect->target].collisionRadius;
    }
    if (effect->frame >= 0 && effect->frame < 8) {
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSteam)];
            child->pos = effect->pos;
            child->pos.vy = 0;
            angle = rand() & 0xFFF;
            child->pos.vx += (rsin(angle) * 250) >> 12;
            child->pos.vz += (rcos(angle) * 250) >> 12;
            child->velocity.vx = (rsin(angle) * 70) >> 12;
            child->velocity.vz = (rcos(angle) * 70) >> 12;
            child->velocity.vy = 0;
        }
    }
    if (effect->frame == 8) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnRage(s32 target, s32 caster) {
    MagicBerserkEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRage)];

    effect->target = target;
    effect->caster = caster;
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    BattleQueueTargetImpact(target);
    BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_BattleModels[target].rootTrans), 0x42);
}
