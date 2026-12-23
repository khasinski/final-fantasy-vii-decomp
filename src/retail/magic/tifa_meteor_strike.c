//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 scale; // of the whole sequence: the size of the impact
    s16 scaleVel;
    s16 rotY;
    s16 rotYVel; // of a shockwave: how slowly it stops
    s16 target;
    s16 clut;
    s16 duration;
    s16 fadeStart;
    s16 pad1C[2];
} TifaMeteorStrikeEffect;

extern TifaMeteorStrikeEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicTifaChargePos;
extern SVECTOR g_MagicDolphinOrigin;

void BattleSpawnPartFlickerEffect(s32 actor);
void MagicSpawnHandSparkles(s32 rightHand);
void MagicTifaCarryTarget(void);
void MagicDrawDolphinJet(void);
void MagicDrawWaterSpiral(void);
void MagicDrawWaterSplash(void);
void MagicDrawShockwaveDamped(void);

// Meteor Strike: Tifa carries the target up and throws it down; a jet and waves rise where it hits the ground.
void MagicTifaMeteorStrike(void) {
    TifaMeteorStrikeEffect* effect;
    TifaMeteorStrikeEffect* spawned;
    s32 size;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == 0) {
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicTifaCarryTarget)];
        spawned->target = effect->target;
    }
    if (effect->frame == 9) {
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicTifaChargePos), 0x15);
    } else if (effect->frame == 31) {
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicTifaChargePos), 0x21);
    }
    if (effect->frame == 45) {
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDolphinJet)];
        size = g_BattleModels[effect->target].collisionRadius + 680;
        if (size > 1900) {
            size = 1900;
        }
        spawned->scale = effect->scale = size;
        spawned->target = effect->target;
        spawned->duration = 5;
    }
    if (effect->frame == 50) {
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWaterSpiral)];
        spawned->pos = g_MagicDolphinOrigin;
        spawned->pos.vy = 0;
        spawned->scale = spawned->scaleVel = (effect->scale << 12) / 2700;
        spawned->rotY = rand() % 4096;
        spawned->rotYVel = rand() % 180 + 262;
        spawned->clut = 0;
        spawned->duration = 18;
        spawned->fadeStart = 12;
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWaterSpiral)];
        spawned->pos = g_MagicDolphinOrigin;
        spawned->pos.vy = 0;
        spawned->scale = spawned->scaleVel = (effect->scale << 12) / 3300;
        spawned->rotY = rand() % 4096;
        spawned->rotYVel = -(rand() % 180 + 262);
        spawned->clut = 64;
        spawned->duration = 18;
        spawned->fadeStart = 12;
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWaterSplash)];
        spawned->pos = g_MagicDolphinOrigin;
        spawned->pos.vy = 0;
        spawned->scale = spawned->scaleVel = (effect->scale << 12) / 3390;
        spawned->duration = 18;
        spawned->fadeStart = 12;
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicDolphinOrigin), 0xFA);
    }
    if (effect->frame >= 50 && effect->frame < 61 && (effect->frame & 1)) {
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShockwaveDamped)];
        spawned->pos.vx = g_MagicDolphinOrigin.vx;
        spawned->pos.vz = g_MagicDolphinOrigin.vz;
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
        MagicSpawnHandSparkles(1);
        MagicSpawnHandSparkles(0);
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
