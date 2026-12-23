//! PSYQ=3.3 CC1=2.7.2
#include "wep3.h"

extern s32 g_MagicTargets;
extern s32 g_MagicTarget;
extern SVECTOR g_MagicBurstPos;

void MagicUpdate(void) {
    MagicWeaponEffect* effect;
    MagicWeaponEffect* child;
    s32 angle; // also a random factor of a size
    s32 radius;
    s32 level;
    s32 count;
    s32 size;
    s32 mask;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame < 64) {
        BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[9], &g_MagicTargetPos);
        g_MagicTargetPos.pad = g_BattleModels[g_MagicTarget].collisionRadius + 0x100;
        g_MagicDirection.vx = g_MagicSourcePos.vx - g_MagicTargetPos.vx;
        g_MagicDirection.vy = g_MagicSourcePos.vy - g_MagicTargetPos.vy;
        g_MagicDirection.vz = g_MagicSourcePos.vz - g_MagicTargetPos.vz;
        VectorNormal(&g_MagicDirection, &g_MagicDirection);
    }
    if (effect->frame >= 6 && effect->frame < 41) {
        if (effect->frame < 20) {
            count = 3;
        } else if (effect->frame < 30) {
            count = 2;
        } else {
            count = 1;
        }
        size = 0x4CC;
        for (i = 0; i < count; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
            angle = rand() % 0x1000;
            radius = (s16)(g_MagicTargetPos.pad / 3) * 2 + rand() % 100;
            child->pos.vx = g_MagicTargetPos.vx + ((rcos(angle) * radius) >> 12);
            child->pos.vy = g_MagicTargetPos.vy + (200 - rand() % 400);
            child->pos.vz = g_MagicTargetPos.vz + ((rsin(angle) * radius) >> 12);
            radius = rand() % 90 + 90;
            child->velocity.vx = (rcos(angle) * radius) >> 12;
            child->velocity.vy = -(rand() % 20 + 26);
            child->velocity.vz = (rsin(angle) * radius) >> 12;
            angle = rand() % 0x600 + 0xD00;
            child->size = (size * angle) >> 12;
        }
    }
    if (effect->frame == 14) {
        g_MagicBurstPos.vx = g_MagicTargetPos.vx + ((g_MagicDirection.vx * 240) >> 12);
        g_MagicBurstPos.vy = g_MagicTargetPos.vy + ((g_MagicDirection.vy * 240) >> 12);
        g_MagicBurstPos.vz = g_MagicTargetPos.vz + ((g_MagicDirection.vz * 240) >> 12);
        size = 0x14CC;
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
            angle = (rand() % 0x400 + 0x200) * i;
            radius = 280 - rand() % 560;
            radius += i * 70;
            child->pos.vx = g_MagicBurstPos.vx + ((rcos(angle) * radius) >> 12);
            child->pos.vy = g_MagicBurstPos.vy + (-80 - rand() % 160);
            child->pos.vz = g_MagicBurstPos.vz + ((rsin(angle) * radius) >> 12);
            angle = rand() % 0x900 + 0xB00;
            child->velocity.vx = rand() % 0x1000;
            child->velocity.vy = rand() % 0x80 + 0x40;
            child->velocity.vz = child->velocity.vx >> 1;
            child->velocity.pad = rand() % 96 + 32;
            child->size = 0;
            child->growth = (size * angle) >> 12;
            child->delay = rand() % 6;
            child->growFrames = rand() % 14 + 28;
            child->growth /= child->growFrames;
        }
    }
    if (effect->frame == 20) {
        g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRays)].delay = 0;
    }
    if (effect->frame >= 64 && effect->frame < 95 && !(effect->frame & 1)) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateOrb)];
        child->pos = g_MagicSourcePos;
        child->pos.vx += 2200 - rand() % 4400;
        child->pos.vy = -(rand() % 700 + 150);
        child->pos.vz += 1100 - rand() % 2200;
        child->delay = effect->delay;
        if (++effect->delay >= TRAIL_COUNT) {
            effect->delay = 0;
        }
    }
    if (effect->frame == 60) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlow)];
        child->pos = g_MagicTargetPos;
        child->size = child->growth = 0xAAA;
    }
    if (effect->frame >= 66 && effect->frame < 111) {
        g_BattleWorldView.u.trans.vy = (effect->frame & 1) * 80;
    }
    if (effect->frame == 6) {
        BattleAkaoCommand(0x28, BattlePositionToStereoPan(&g_MagicTargetPos), 0x1CF);
    }
    if (effect->frame == 44) {
        BattleAkaoCommand(0x28, BattlePositionToStereoPan(&g_MagicTargetPos), 0x78);
    }
    if (effect->frame == 20) {
        BattleAkaoCommand(0x29, BattlePositionToStereoPan(&g_MagicTargetPos), 0x217);
    }
    if (effect->frame < 20) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        level = 0;
    } else if (effect->frame >= 20 && effect->frame < 60) {
        level = (effect->frame - 20) * 51;
    } else if (effect->frame >= 122) {
        level = 0x800 - (effect->frame - 122) * 0x100;
    } else {
        level = 0x800;
    }
    if (effect->frame == 120) {
        for (i = 0; i < 10; i++) {
            mask = 1 << i;
            if (g_MagicTargets & mask) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 130) {
        level = 0;
        g_BattleWorldView.u.trans.vy = 0;
        effect->startFrame = EFFECT_DONE;
    }
    SET_STAGE_FADE(level);
    effect->frame++;
}
