//! PSYQ=3.3 CC1=2.6.3
#include "jammer.h"

#define PUFF2_KINDS 10
#define WAVE_FRAME 30
#define PULSE_FRAME 54
#define PUFFS_START 57
#define PUFFS_END 64
#define HIT_FRAME 60
#define ATTACK_FRAMES 70

extern s32 g_MagicTargets;
extern u_long g_MagicTexture[];

void MagicDrawScreenWave(void);

// Chips fly to the middle of the targets, a wave runs through the picture, then puffs burst out of every target.
void MagicUpdateAttack(void) {
    SVECTOR offset;
    SVECTOR rotation;
    MATRIX matrix;
    s32 flag;
    MagicJammerEffect* effect = CURRENT_EFFECT;
    MagicJammerEffect* child;
    s16 angle;
    s16 i;
    s16 j;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame < CHIP_SPAWN_FRAMES) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawChip)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            child->velocity.vx = (effect->velocity.vx - effect->pos.vx) / CHIP_FLIGHT;
            child->velocity.vy = (effect->velocity.vy - effect->pos.vy) / CHIP_FLIGHT;
            child->velocity.vz = (effect->velocity.vz - effect->pos.vz) / CHIP_FLIGHT;
            angle = rand() % 4096;
            offset.vx = (rcos(angle) * 100) >> 12;
            offset.vy = (rsin(angle) * 100) >> 12;
            offset.vz = 0;
            rotation.vx = rotation.vz = 0;
            rotation.vy = child->yaw =
                ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
            RotMatrixYXZ(&rotation, &matrix);
            matrix.t[0] = child->velocity.vx;
            matrix.t[1] = child->velocity.vy;
            matrix.t[2] = child->velocity.vz;
            SetRotMatrix(&matrix);
            SetTransMatrix(&matrix);
            RotTransSV(&offset, &child->velocity, &flag);
            child->kind = rand() % CHIP_KINDS;
        }
    }
    if (effect->frame == WAVE_FRAME) {
        BattleEffectRegister(MagicDrawScreenWave);
#ifdef RETAIL_JP
        BattleFixedPointRampUpdateInit(0x1000, 10);
        g_BattleStageFarColor.r = 0;
        g_BattleStageFarColor.g = 0x20;
        g_BattleStageFarColor.b = 0;
#endif
    }
    if (effect->frame == PULSE_FRAME) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPulse)];
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
            }
        }
        BattlePlaySoundAtActor(0x189, -1, AKAO_PAN_CENTER);
    }
    if (effect->frame >= PUFFS_START && effect->frame < PUFFS_END) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                for (j = 0; j < 2; j++) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
                    BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                    child->pos.vx += rand() % (PUFF_SPREAD * 2) - PUFF_SPREAD;
                    child->pos.vy += rand() % (PUFF_SPREAD * 2) - PUFF_SPREAD;
                    child->pos.vz += rand() % (PUFF_SPREAD * 2) - PUFF_SPREAD;
                    child->kind = rand() % PUFF2_KINDS;
                    child->scale = rand() % 3 * 0x800 + 0x1000;
                    angle = rand() % 4096;
                    offset.vx = (rcos(angle) * 60) >> 12;
                    offset.vy = (rsin(angle) * 60) >> 12;
                    offset.vz = 0;
                    rotation.vx = rotation.vz = 0;
                    rotation.vy = rand() % 4096;
                    RotMatrixYXZ(&rotation, &matrix);
                    matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
                    SetRotMatrix(&matrix);
                    SetTransMatrix(&matrix);
                    RotTransSV(&offset, &child->velocity, &flag);
                }
            }
        }
    }
    if (effect->frame == HIT_FRAME) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (++effect->frame == ATTACK_FRAMES) {
        BattleFixedPointRampUpdateInit(0, 10);
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    MagicJammerEffect* effect;

    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targets;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattlePlaySoundAtActor(0x11E, caster, 0);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleEntityGetCenter(targets, &effect->velocity);
#ifndef RETAIL_JP
    BattleFixedPointRampUpdateInit(0xF00, 10);
    g_BattleStageFarColor.r = 0;
    g_BattleStageFarColor.g = 0x20;
    g_BattleStageFarColor.b = 0;
#endif
}
