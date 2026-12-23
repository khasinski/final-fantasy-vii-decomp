//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame; // of the trail of rings: how many there are
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    SVECTOR offset; // from its root to its middle
    s16 scale;
    s16 pad1E;
} MagicBlowEffect;

extern MagicBlowEffect g_BattleEffectSlots[];
extern s32 g_MagicTarget;
extern s32 g_MagicCaster;
extern SVECTOR g_MagicTargetRoot;
extern MATRIX g_MagicMatrix;
extern MATRIX g_MagicView;
extern u8 g_MagicTargetFlags;
extern SVECTOR* g_MagicCasterPos;
extern s16 g_BattleKilledTargetMask;

void MagicDrawBurst(void);
void MagicUpdateRings(void);
void MagicSpawnSmoke(void);
void MagicUpdateThrown(void);

// Throws the target away if it is dead.
void MagicUpdateBlow(void) {
    MagicBlowEffect* effect = CURRENT_EFFECT;
    MagicBlowEffect* child;
    SVECTOR center;

    CompMatrix(&g_BattleWorldView.m, &g_MagicMatrix, &g_MagicView);
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 15) {
        RotMatrixYXZ(&((BattleModelSub*)&g_BattleModels[g_MagicCaster].stageMatrix)->rot, &g_MagicMatrix);
        BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], g_MagicCasterPos);
        g_MagicMatrix.t[0] = g_MagicCasterPos->vx;
        g_MagicMatrix.t[1] = 0;
        g_MagicMatrix.t[2] = g_MagicCasterPos->vz;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
        child->pos.vx = 0;
        child->pos.vy = -500;
        child->pos.vz = -500;
        child->rotation.vx = child->rotation.vy = child->rotation.vz = 0;
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(g_MagicCasterPos), 0x163);
    }
    if (effect->frame == 15) {
        BattleEffectRegister(MagicSpawnSmoke);
    }
    if (effect->frame == 15) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRings)];
        child->startFrame = 0;
    }
    if (effect->frame == 15) {
        if ((g_BattleKilledTargetMask >> g_MagicTarget) & 1) {
            BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &center);
            g_MagicTargetRoot = g_BattleModels[g_MagicTarget].rootTrans;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateThrown)];
            child->pos = g_BattleModels[g_MagicTarget].rootTrans;
            child->rotation.vx = -(rsin(g_BattleModels[g_MagicCaster].rootRot.vy) * 500) >> 12;
            child->rotation.vy = -500;
            child->rotation.vz = -(rcos(g_BattleModels[g_MagicCaster].rootRot.vy) * 500) >> 12;
            child->offset.vx = (rsin(g_BattleModels[g_MagicTarget].rootRot.vy) *
                (center.vx - g_BattleModels[g_MagicTarget].rootTrans.vx)) >> 12;
            child->offset.vy = center.vy - g_BattleModels[g_MagicTarget].rootTrans.vy;
            child->offset.vz = (rcos(g_BattleModels[g_MagicTarget].rootRot.vy) *
                (center.vz - g_BattleModels[g_MagicTarget].rootTrans.vz)) >> 12;
            child->scale = g_BattleModels[g_MagicTarget].scale;
            g_MagicTargetFlags = g_BattleModels[g_MagicTarget].specialFlags;
            g_BattleModels[g_MagicTarget].specialFlags |= 0x10;
        } else {
            BattleQueueTargetImpact(g_MagicTarget);
        }
    }
    if (effect->frame == 60) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicAttachTarget(s32 target, s32 caster) {
    g_MagicTarget = target;
    g_MagicCaster = caster;
    BattleEffectRegister(MagicUpdateBlow);
}
