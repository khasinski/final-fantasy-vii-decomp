//! PSYQ=3.3 CC1=2.6.3
#include "s_beam.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 target;
    s16 scale;
    s16 depthBias;
    s16 pad1A[3];
} SBeamSpawnEffect;

extern SBeamSpawnEffect g_BattleEffectSlots[];

void MagicSpawnSubBeams(void) {
    SBeamSpawnEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    SBeamSpawnEffect* beam;
    SBeamSpawnEffect* flash;

    if (!g_BattlePaused) {
        if ((s16)(slot->frame % 3) == 0) {
            beam = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSubBeam)];
            beam->pos.vx = g_MagicTargetCenter.vx - 3000 + rand() % 6000;
            beam->pos.vy = 0;
            beam->pos.vz = g_MagicTargetCenter.vz - 3000 + rand() % 6000;
            beam->depthBias = -300;
            beam->rot.vy = 0;
            beam->rot.vz = 0;
            beam->rot.vx = g_MagicBeamPitch;

            flash = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeamFlash)];
            flash->pos = beam->pos;
            flash->scale = 0x800;
        }
        if (++slot->frame >= 33) {
            slot->state = -1;
        }
    }
}

void MagicSpawnTargetBeam(s32 index, s32 arg) {
    SBeamSpawnEffect* child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMainImpact)];

    if ((g_MagicTargetMask >> index) & 1) {
        BattleGetPartPosition(index, g_BattleModels[index].boneIndices[0], &child->pos);
        child->pos.vy = 0;
        child->target = index;
        child->depthBias = g_BattleModels[index].collisionRadius;
    } else {
        child->pos.vx = g_MagicTargetCenter.vx - 3000 + rand() % 6000;
        child->pos.vy = 0;
        child->pos.vz = g_MagicTargetCenter.vz - 3000 + rand() % 6000;
        child->depthBias = 1000;
        child->target = -1;
    }
}

void MagicTickSBeam(void) {
    SBeamSpawnEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    SBeamSpawnEffect* child;

    if (!g_BattlePaused) {
        if (slot->frame == 18) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBeamHits)];
            child->state = 0;
            BattleAkaoCommand(0x20, 0x40, 0x246);
        }
        if (slot->frame == 90) {
            MagicAnimationRegister(0x3F0, 0, 5, MagicSpawnTargetBeam);
            BattleEffectRegister(MagicSpawnSubBeams);
            slot->state = -1;
        }
        slot->frame++;
    }
}
