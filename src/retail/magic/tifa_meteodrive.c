//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 scale;
    s16 scaleVel;
    s16 pad10[2];
    s16 target;
    s16 pad16;
    s16 duration;
    s16 fadeStart;
    s16 pad1C[2];
} TifaMeteodriveEffect;

extern TifaMeteodriveEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicTifaChargePos;

// Meteodrive: the target is lifted and thrown over Tifa's shoulder. Impact, dust and a shaking camera.
void MagicTifaMeteodrive(void) {
    TifaMeteodriveEffect* effect;
    TifaMeteodriveEffect* spawned;
    s32 radius;
    s32 diameter;
    s32 size;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == 0) {
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicTifaThrowTarget)];
        spawned->target = effect->target;
    }
    if (effect->frame == 36) {
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicTifaChargePos), 0xE7);
    }
    if (effect->frame == 42) {
        i = g_BattleModels[effect->target].collisionRadius + 320; // the size of the wave
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShockwave)];
        spawned->pos = g_MagicTifaChargePos;
        spawned->pos.vy = 0;
        spawned->scale = spawned->scaleVel = (i << 12) / 3600;
        spawned->duration = 10;
        spawned->fadeStart = 6;
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicTifaChargePos), 0x14);
    }
    if (effect->frame >= 42 && effect->frame < 44) {
        radius = g_BattleModels[effect->target].collisionRadius + 320;
        diameter = radius * 2;
        size = radius >> 1;
        if (size < 320) {
            size = 320;
        }
        for (i = 0; i < 6; i++) {
            spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHitBurstB)];
            spawned->pos.vx = g_MagicTifaChargePos.vx + rand() % diameter - radius;
            spawned->pos.vy = -(rand() % radius);
            spawned->pos.vz = g_MagicTifaChargePos.vz + rand() % diameter - radius;
            spawned->scale = (size * ((rand() % 0xA00 + 0x800) << 4)) >> 12;
            spawned->duration = 0;
        }
    }
    if (effect->frame == 34) {
        BattleSpawnPartFlickerEffect(g_MagicCaster);
        MagicSpawnHandSparkles(1);
    }
    if (effect->frame >= 43 && effect->frame < 47) {
        g_BattleWorldView.u.trans.vy = (effect->frame & 1) * 160;
    }
    if (effect->frame == 43) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame >= 47) {
        g_BattleWorldView.u.trans.vy = 0;
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
