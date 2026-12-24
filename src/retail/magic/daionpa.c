//! PSYQ=3.3 CC1=2.6.3
#include "daionpa.h"

extern s32 g_MagicTargets;
extern u_long g_MagicTexture[];

// Chips fly from the caster to the targets, then every target gives off puffs.
void MagicUpdateSonic(void) {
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
    if (effect->frame < 20) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawChip)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            child->velocity.vx = (effect->velocity.vx - effect->pos.vx) / 15;
            child->velocity.vy = (effect->velocity.vy - effect->pos.vy) / 15;
            child->velocity.vz = (effect->velocity.vz - effect->pos.vz) / 15;
            angle = rand() % 4096;
            offset.vx = rcos(angle) * 100 >> 12;
            offset.vy = rsin(angle) * 100 >> 12;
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
            child->kind = rand() % 7;
        }
    }
    if (effect->frame == 30) {
        BattleEffectRegister(MagicDrawScreenWave);
#ifdef RETAIL_JP
        BattleFixedPointRampUpdateInit(0x1000, 10);
        g_BattleStageFarColor.r = 0;
        g_BattleStageFarColor.g = 0;
        g_BattleStageFarColor.b = 0x20;
#endif
        BattlePlaySoundAtActor(0xF6, -1, AKAO_PAN_CENTER);
    }
    if (effect->frame == 54) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPulse)];
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
            }
        }
        BattlePlaySoundAtActor(0x189, -1, AKAO_PAN_CENTER);
    }
    if (effect->frame >= 57 && effect->frame < 64) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                for (j = 0; j < 2; j++) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
                    BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                    child->pos.vx += rand() % 1200 - 600;
                    child->pos.vy += rand() % 1200 - 600;
                    child->pos.vz += rand() % 1200 - 600;
                    child->kind = rand() % 6;
                    child->scale = rand() % 3 * 0x800 + 0x1000;
                    angle = rand() % 4096;
                    offset.vx = rcos(angle) * 60 >> 12;
                    offset.vy = rsin(angle) * 60 >> 12;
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
    if (effect->frame == 60) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (++effect->frame == 70) {
        BattleFixedPointRampUpdateInit(0, 10);
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    MagicJammerEffect* effect;

    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targets;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSonic)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[8], &effect->pos);
    BattleEntityGetCenter(targets, &effect->velocity);
    BattlePlaySoundAtActor(0x118, caster, 0);
#ifndef RETAIL_JP
    BattleFixedPointRampUpdateInit(0xF00, 10);
    g_BattleStageFarColor.r = 0;
    g_BattleStageFarColor.g = 0;
    g_BattleStageFarColor.b = 0x20;
#endif
}
