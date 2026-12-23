//! PSYQ=3.3 CC1=2.6.3
#include "lasboss.h"

extern s16 g_MagicTargets;
extern s16 g_MagicTunnelScale;
extern u8 g_BattleMenuLocked;

void MagicUpdateAttack(void) {
    MagicRiseEffect* effect = CURRENT_EFFECT;
    MagicRiseEffect* child;
    SVECTOR unused[7];
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCharge)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->scale = 0;
        g_AkaoCmd.opcode = 0x28;
        g_AkaoCmd.params[0] = 0x40;
        g_AkaoCmd.params[1] = 0x13D;
        AkaoExec();
    }
    if (effect->frame < 70) {
        if (effect->frame < 40) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = -400;
            child->pos.vz = effect->pos.vz;
            child->velocity.vy = -50;
            child->angle = rand() % 2048 - 1024;
            child->scale = rand() % 1000 + 500;
            child->speed = 0x3000;
        } else {
            for (i = 0; i < 2; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
                child->pos.vx = effect->pos.vx;
                child->pos.vy = -400;
                child->pos.vz = effect->pos.vz;
                child->velocity.vy = -50;
                child->angle = rand() % 2048 - 1024;
                child->scale = rand() % 3000 + 1000;
                child->speed = 0x4000;
            }
        }
    }
    if (effect->frame == 70) {
        BattleEffectRegister(MagicDrawFlash);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBall)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        g_AkaoCmd.opcode = 0x28;
        g_AkaoCmd.params[0] = 0x40;
        g_AkaoCmd.params[1] = 0x182;
        AkaoExec();
        g_AkaoCmd.opcode = 0x29;
        g_AkaoCmd.params[0] = 0x40;
        g_AkaoCmd.params[1] = 0x241;
        AkaoExec();
    }
    if (effect->frame == 110) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeam)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
    }
    if (effect->frame == 130) {
        g_AkaoCmd.opcode = 0x2A;
        g_AkaoCmd.params[0] = 0x40;
        g_AkaoCmd.params[1] = 0x13E;
        AkaoExec();
    }
    if (effect->frame >= 130 && effect->frame < 190) {
        if (effect->frame % 10 == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawTunnel)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawTunnel)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz - 6995;
        }
        if (rand() % 2 == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
            child->pos.vx = 1000;
            child->pos.vy = effect->pos.vy + rand() % 1000 - 500;
            child->pos.vz = rand() % 4000 - 2000;
            child->velocity.vx = 0;
            child->velocity.vy = 0;
            child->velocity.vz = rand() % 1024 - 0x600;
        }
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
            child->pos.vx = rand() % 600 + 1600;
            child->pos.vz = rand() % 4000 - 1000;
            child->pos.vy = -rand() % 400;
            child->velocity.vx = 0;
            child->velocity.vy = -200;
            child->velocity.vz = rand() % 100 + 400;
        }
        if (effect->frame >= 170) {
            g_MagicTunnelScale -= 600;
        }
    }
    if (effect->frame == 180) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (++effect->frame == 200) {
        g_AkaoCmd.opcode = 0x28;
        g_AkaoCmd.params[0] = 0x40;
        g_AkaoCmd.params[1] = 0x0;
        AkaoExec();
        g_BattleMenuLocked = 0;
        effect->startFrame = EFFECT_DONE;
    }
}
