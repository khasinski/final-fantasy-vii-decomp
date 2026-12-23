//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 size;
    s16 pad0E[3];
    s16 target;
    s16 pad16[5];
} TifaBlowSequence;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 velX;
    s16 velY;
    s16 velZ;
    s16 accelY;
    s16 scale;
    s16 pad16;
    s16 rotX;
    s16 rotXVel;
    s16 duration;
    s16 fadeStart;
} TifaBlowDolphin;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 scale;
    s16 scaleVel;
    s16 scaleY;
    s16 scaleYVel;
    s16 pad14[2];
    s16 duration;
    s16 fadeStart;
    s16 pad1C[2];
} TifaBlowRing;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C;
    s16 velY;
    s16 pad10;
    s16 accelY;
    s16 scale;
    s16 pad16[3];
    s16 duration;
    s16 delay;
} TifaBlowPuff;

typedef union {
    TifaBlowSequence sequence;
    TifaBlowDolphin dolphin;
    TifaBlowRing ring;
    TifaBlowPuff puff;
} TifaBlowEffect;

extern TifaBlowEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicCasterPos;

extern s32 g_MagicFlashFrames[6];
extern s32 g_MagicFlashHeights[6];

// Dolphin Blow: the dolphin leaps out of the ground behind Tifa, puffs rise around it and flashes mark the hit.
// Every spawn works out its distance behind Tifa again; with one shared value the registers differ.
void MagicTifaDolphinBlow(void) {
    TifaBlowEffect* effect;
    TifaBlowEffect* spawned;
    s32 size;
    s32 dist;
    s32 radius;
    s32 height;
    s32 speed;
    s32 accel;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    BattleGetPartPosition(g_MagicCaster, 1, &g_MagicCasterPos);
    if (effect->sequence.frame == 10) {
        size = g_BattleModels[g_MagicCaster].collisionRadius + 50;
        i = g_BattleModels[g_MagicCaster].rootRot.vy;
        if (size > 0x640) {
            size = 0x640;
        }
        if (size < 0x100) {
            size = 0x100;
        }
        effect->sequence.size = size;
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMeteorRock)];
        dist = -(size * 300 / 256);
        spawned->dolphin.pos.vx = g_MagicCasterPos.vx + ((dist * rsin(i)) >> 12);
        spawned->dolphin.pos.vz = g_MagicCasterPos.vz + ((dist * rcos(i)) >> 12);
        spawned->dolphin.pos.vy -= size * 400 / 256;
        spawned->dolphin.velX = (g_MagicCasterPos.vx - spawned->dolphin.pos.vx) / 20;
        spawned->dolphin.velY = -(size * 480) / 256;
        spawned->dolphin.velZ = (g_MagicCasterPos.vz - spawned->dolphin.pos.vz) / 20;
        spawned->dolphin.accelY = size * 60 / 256;
        spawned->dolphin.scale = size * 16;
        spawned->dolphin.rotX = 0;
        spawned->dolphin.rotXVel = 5;
        spawned->dolphin.duration = 20;
        spawned->dolphin.fadeStart = 14;
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDomeExpand)];
        dist = -(size * 300 / 256);
        spawned->ring.pos.vx = g_MagicCasterPos.vx + ((dist * rsin(i)) >> 12);
        spawned->ring.pos.vy = 0;
        spawned->ring.pos.vz = g_MagicCasterPos.vz + ((dist * rcos(i)) >> 12);
        spawned->ring.scaleY = (size << 12) / 750;
        spawned->ring.scale = spawned->ring.scaleVel = spawned->ring.scaleY / 3;
        spawned->ring.scaleYVel = -(spawned->ring.scaleY / 24);
        spawned->ring.duration = 20;
        spawned->ring.fadeStart = 14;
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRingExpand)];
        dist = -(size * 300 / 256);
        spawned->ring.pos.vx = g_MagicCasterPos.vx + ((dist * rsin(i)) >> 12);
        spawned->ring.pos.vy = 0;
        spawned->ring.pos.vz = g_MagicCasterPos.vz + ((dist * rcos(i)) >> 12);
        spawned->ring.scale = spawned->ring.scaleVel = (size << 12) / 1350;
        spawned->ring.duration = 20;
        spawned->ring.fadeStart = 14;
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicCasterPos), 0x196);
    }
    if (effect->sequence.frame >= 10 && effect->sequence.frame < 14) {
        size = g_BattleModels[g_MagicCaster].collisionRadius;
        i = g_BattleModels[g_MagicCaster].rootRot.vy;
        if (size > 1266) {
            size = 1266;
        }
        if (size < 0x100) {
            size = 0x100;
        }
        dist = -(effect->sequence.size * 300 / 256);
        g_MagicBurstPos.vx = g_MagicCasterPos.vx + ((dist * rsin(i)) >> 12);
        g_MagicBurstPos.vz = g_MagicCasterPos.vz + ((dist * rcos(i)) >> 12);
        radius = size * 580 / 256;
        speed = size * 470 / 256;
        accel = size * 58 / 256;
        height = size * 300 / 256;
        for (i = 0; i < 18; i++) {
            spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRiseSpark)];
            spawned->puff.pos.vx = g_MagicBurstPos.vx + rand() % (radius * 2) - radius;
            spawned->puff.pos.vy = -(rand() % height);
            spawned->puff.pos.vz = g_MagicBurstPos.vz + rand() % (radius * 2) - radius;
            spawned->puff.velY = -(speed + rand() % (speed >> 2));
            spawned->puff.accelY = accel + rand() % (accel >> 2);
            dist = rand() % 0x500 + 0x700;
            spawned->puff.scale = (size * (dist << 3)) >> 12;
            spawned->puff.duration = 10;
            spawned->puff.delay = rand() % 4;
        }
    }
    if (effect->sequence.frame >= g_MagicFlashFrames[0] && effect->sequence.frame <= g_MagicFlashFrames[5]) {
        BattleGetPartPosition(effect->sequence.target, g_BattleModels[effect->sequence.target].boneIndices[0],
                              &g_MagicBurstPos);
        for (i = 0; i < 6; i++) {
            if (effect->sequence.frame == g_MagicFlashFrames[i]) {
                spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
                spawned->sequence.pos.vx = g_MagicBurstPos.vx + rand() % 500 - 250;
                spawned->sequence.pos.vy = g_MagicFlashHeights[i];
                spawned->sequence.pos.vz = g_MagicBurstPos.vz + rand() % 500 - 250;
                size = rand() % 0x400 + 0xD00;
                spawned->sequence.size = (size * 0x999) >> 12;
            }
        }
    }
    if (effect->sequence.frame == 10 || effect->sequence.frame == 16) {
        BattleSpawnPartFlickerEffect(g_MagicCaster);
        MagicSpawnHandSparkles(1);
    }
    if (effect->sequence.frame == 11) {
        BattleQueueTargetImpact(effect->sequence.target);
    }
    if (effect->sequence.frame >= 23) {
        effect->sequence.startFrame = EFFECT_DONE;
    }
    effect->sequence.frame++;
}
