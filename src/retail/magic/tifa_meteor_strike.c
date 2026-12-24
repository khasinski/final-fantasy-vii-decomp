//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"


void MagicTifaCarryTarget(void);
void MagicDrawFallShell(void);
void MagicDrawImpactDome(void);
void MagicDrawImpactCrown(void);
void MagicDrawShockwaveDamped(void);

// Meteor Strike: Tifa carries the target up and throws it down;
// a crown, two domes and waves rise where it hits the ground.
void MagicTifaMeteorStrike(void) {
    TifaBlastEffect* effect;
    TifaBlastEffect* spawned;
    s32 size;

    if (g_BattlePaused) {
        return;
    }
    effect = &CURRENT_EFFECT->blast;
    if (effect->frame == 0) {
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicTifaCarryTarget)].blast;
        spawned->target = effect->target;
    }
    if (effect->frame == 9) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_MagicTifaChargePos), 0x15);
    } else if (effect->frame == 31) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_MagicTifaChargePos), 0x21);
    }
    if (effect->frame == 45) {
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFallShell)].blast;
        size = g_BattleModels[effect->target].collisionRadius + 680;
        if (size > MAX_TARGET_RADIUS) {
            size = MAX_TARGET_RADIUS;
        }
        spawned->scale = effect->scale = size;
        spawned->target = effect->target;
        spawned->duration = 5;
    }
    if (effect->frame == 50) {
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpactDome)].blast;
        spawned->pos = g_MagicTargetHome;
        spawned->pos.vy = 0;
        spawned->scale = spawned->scaleVel = (effect->scale << 12) / 2700;
        spawned->rotY = rand() % 4096;
        spawned->rotYVel = rand() % 180 + 262;
        spawned->clut = 0;
        spawned->duration = 18;
        spawned->fadeStart = 12;
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpactDome)].blast;
        spawned->pos = g_MagicTargetHome;
        spawned->pos.vy = 0;
        spawned->scale = spawned->scaleVel = (effect->scale << 12) / 3300;
        spawned->rotY = rand() % 4096;
        spawned->rotYVel = -(rand() % 180 + 262);
        spawned->clut = 64;
        spawned->duration = 18;
        spawned->fadeStart = 12;
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpactCrown)].blast;
        spawned->pos = g_MagicTargetHome;
        spawned->pos.vy = 0;
        spawned->scale = spawned->scaleVel = (effect->scale << 12) / 3390;
        spawned->duration = 18;
        spawned->fadeStart = 12;
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_MagicTargetHome), 0xFA);
    }
    if (effect->frame >= 50 && effect->frame < 61 && (effect->frame & 1)) {
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShockwaveDamped)].blast;
        spawned->pos.vx = g_MagicTargetHome.vx;
        spawned->pos.vz = g_MagicTargetHome.vz;
        size = (effect->frame - 50) * (rand() % 55 + 190) + 290;
        spawned->pos.vy = -((effect->scale * size) / 800);
        size = rand() % 300 + 220 + (effect->frame - 50) * (rand() % 25);
        spawned->scale = spawned->scaleVel = ((effect->scale << 12) / size) / 4;
        spawned->rotYVel = 5;
        spawned->duration = 10;
        spawned->fadeStart = 4;
    }
    if (effect->frame == 28 || effect->frame == 58) {
        BattleSpawnPartFlickerEffect(g_MagicCaster);
        MagicSpawnFootSparkles(1);
        MagicSpawnFootSparkles(0);
    }
    if (effect->frame >= 49 && effect->frame < 57) {
        g_BattleWorldView.u.trans.vy = (effect->frame & 1) * 250;
    }
    if (effect->frame == 55) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame >= 60) {
        g_BattleWorldView.u.trans.vy = 0;
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
