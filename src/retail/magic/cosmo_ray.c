//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicCosmoEffect;

extern MagicCosmoEffect g_BattleEffectSlots[];
extern MagicCosmoEffect g_BattleDetachedSlots[];
extern SVECTOR g_MagicSphereRotation;
extern ModelRenderDesc g_MagicSphere;
extern s16 g_MagicBeamLevel;
extern SVECTOR g_MagicBeamRotation;
extern ModelRenderDesc g_MagicBeam;
extern u_long g_MagicBeamModel[];
extern u_long* g_MagicBeamGlowModels[8];
extern MATRIX g_MagicBurstBasis;
extern SVECTOR g_MagicPillarRotation;
extern ModelRenderDesc g_MagicPillar;
extern u_long* g_MagicPillarModels[8];
extern u_long g_MagicPillarCoreModel[];
extern SVECTOR g_MagicStreakRotation;
extern VECTOR g_MagicStreakScale;
extern ModelRenderDesc g_MagicStreak;

void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);
void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* matrix);
void MagicDrawGlint(void);
void MagicDrawRock(void);
void MagicDrawBattleImpact(void);

void MagicDrawSphere(void) {
    MATRIX matrix;
    MATRIX view;
    VECTOR scale;
    MagicCosmoEffect* effect = CURRENT_EFFECT;

    RotMatrixYXZ(&g_MagicSphereRotation, &matrix);
    scale.vx = scale.vy = scale.vz = effect->frame * 2000;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicSphere.color = effect->frame * 256;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicSphere, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 30) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBeam(void) {
    MATRIX matrix;
    MATRIX view;
    VECTOR scale;
    MagicCosmoEffect* effect = CURRENT_EFFECT;

    RotMatrixYXZ(&g_MagicBeamRotation, &matrix);
    MulMatrix0(&g_MagicBurstBasis, &matrix, &matrix);
    scale.vx = scale.vz = 0x5000 - effect->frame * 600;
    scale.vy = 0x4000;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicBeam.color = 0x1000 - g_MagicBeamLevel * 256;
    g_MagicBeam.model = g_MagicBeamModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeam, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicBeam.model = g_MagicBeamGlowModels[effect->frame % 8];
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeam, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame >= 22) {
            g_MagicBeamLevel--;
        }
        if (++effect->frame == 30) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Grows while rocks and hits come up around it, and shakes the camera.
void MagicDrawPillar(void) {
    MATRIX matrix;
    MATRIX view;
    VECTOR scale;
    MagicCosmoEffect* effect = CURRENT_EFFECT;
    MagicCosmoEffect* child;
    s16 radius;
    s16 angle;
    s16 i;

    RotMatrixYXZ(&g_MagicPillarRotation, &matrix);
    scale.vx = scale.vz = effect->frame * 400 + 0x1000;
    scale.vy = 0x7F00;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPillar.color = effect->frame * 68;
    g_MagicPillar.model = g_MagicPillarModels[effect->frame % 8];
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicPillar, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicPillar.model = g_MagicPillarCoreModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicPillar, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        radius = effect->frame * 70 + 400;
        if (effect->frame < 50) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRock)];
            angle = rand() % 4096;
            child->pos.vx = effect->pos.vx + ((rsin(angle) * radius) >> 12);
            child->pos.vz = effect->pos.vz + ((rcos(angle) * radius) >> 12);
            child->pos.vy = 0;
            child->kind = rand() % 4;
            child->angle = rand() % 4096;
        }
        for (i = 0; i < 4; i++) {
            child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawBattleImpact)];
            angle = rand() % 4096;
            child->pos.vx = effect->pos.vx + ((rsin(angle) * radius) >> 12);
            child->pos.vz = effect->pos.vz + ((rcos(angle) * radius) >> 12);
            child->pos.vy = 0;
        }
        g_BattleCameraTarget.vy += 64 - effect->frame % 2 * 128;
        if (++effect->frame == 60) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Flies into the orb and leaves a glint there.
void MagicDrawStreak(void) {
    MATRIX matrix;
    MATRIX basis;
    MATRIX view;
    MagicCosmoEffect* effect = CURRENT_EFFECT;
    MagicCosmoEffect* child;

    BattleMatrixFromDirection(&effect->velocity, &basis);
    RotMatrixYXZ(&g_MagicStreakRotation, &matrix);
    MulMatrix0(&basis, &matrix, &matrix);
    ScaleMatrix(&matrix, &g_MagicStreakScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicStreak, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == 9) {
            child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawGlint)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            effect->startFrame = EFFECT_DONE;
        }
    }
}
