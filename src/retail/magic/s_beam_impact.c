//! PSYQ=3.3 CC1=2.6.3
#include "s_beam.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot; // or the speed of a piece
    s16 target;
    s16 scale; // or the turn of a piece about X
    s16 depthBias; // or its turn about Y
    s16 pad1A[3];
} SBeamImpactEffect;

extern SBeamImpactEffect g_BattleEffectSlots[];

void MagicDrawMainBeam(void);
void MagicDrawBeamCore(void);
void MagicSpawnBeamRings(void);
void MagicDrawBeamDebris(void);

void MagicDrawBeamFlash(void) {
    SBeamImpactEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 t = (slot->frame << 12) / 10;
    s32 s;

    g_MagicFlashModel.color = (-(t * 0x80) >> 12) + 0x80;
    t = ((t * 0xE00) >> 12) + 0x200;
    s = (u32)(slot->scale * t) >> 12;
    g_MagicFlashMat.m[0][0] = g_MagicFlashMat.m[1][1] = g_MagicFlashMat.m[2][2] = s;
    g_MagicFlashMat.t[0] = slot->pos.vx;
    g_MagicFlashMat.t[1] = 0;
    g_MagicFlashMat.t[2] = slot->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicFlashMat, g_MagicFlashWork);
    SetRotMatrix(g_MagicFlashWork);
    SetTransMatrix(g_MagicFlashWork);
    g_MagicPrim = BattleModelAddPrims(&g_MagicFlashModel, &g_cDb->ot[0xFFF], 0, g_MagicPrim);
    if (!g_BattlePaused) {
        if (++slot->frame >= 10) {
            slot->state = -1;
        }
    }
}

// Where a beam hits: the core, rings, pieces and a flash on the ground.
void MagicDrawMainImpact(void) {
    SBeamImpactEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    SBeamImpactEffect* child;
    SVECTOR* vector;
    MATRIX* matrix;
    s32 i;

    if (!g_BattlePaused) {
        vector = (SVECTOR*)0x1F800000;
        matrix = (MATRIX*)0x1F800008;
        if (slot->frame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMainBeam)];
            child->pos = slot->pos;
            child->pos.vy = 0;
            child->rot.vy = 0;
            child->rot.vz = 0;
            child->depthBias = -1000;
            child->rot.vx = g_MagicBeamPitch;
        }
        if (slot->frame == 1) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeamCore)];
            child->pos = slot->pos;
            child->rot.vz = child->rot.vy = child->rot.vx = 0;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicSpawnBeamRings)];
            child->pos = slot->pos;
            for (i = 0; i < 15; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeamDebris)];
                child->pos = slot->pos;
                vector->vx = 0;
                vector->vy = rand() & 0xFFF;
                vector->vz = -((rand() & 0x1FF) + 0x200);
                RotMatrixYXZ(vector, matrix);
                vector->vx = rand() % 300 + 500;
                vector->vy = 0;
                vector->vz = 0;
                ApplyMatrixSV(matrix, vector, &child->rot);
                child->scale = rand() & 0x3F;
                child->depthBias = rand() & 0x3F;
            }
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeamFlash)];
            child->pos = slot->pos;
            child->scale = 0x2000;
            if (slot->target != -1) {
                BattleQueueTargetImpact(slot->target);
            }
            slot->state = -1;
        }
        slot->frame++;
    }
}
