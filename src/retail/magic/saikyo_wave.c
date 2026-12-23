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
} MagicWaveEffect;

extern MagicWaveEffect g_BattleEffectSlots[];
extern VECTOR g_MagicRockScale;
extern ModelRenderDesc g_MagicRock;
extern u_long* g_MagicRockModels[4];
extern SpriteRenderDesc g_MagicStone;
extern SVECTOR g_MagicWaveRotation;
extern VECTOR g_MagicWaveScale;
extern ModelRenderDesc g_MagicWave;
extern u_long g_MagicWaveModel[];
extern u_long g_MagicWaveGroundModel[];

void MagicDrawImpactExact(void);

void MagicDrawRock(void) {
    MATRIX matrix;
    MATRIX view;
    SVECTOR rotation;
    MagicWaveEffect* effect = CURRENT_EFFECT;

    rotation.vx = rotation.vy = 0;
    rotation.vz = effect->angle;
    RotMatrix(&rotation, &matrix);
    g_MagicRockScale.vx = g_MagicRockScale.vy = g_MagicRockScale.vz = 0x1000;
    ScaleMatrix(&matrix, &g_MagicRockScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicRock.color = 128 - effect->frame * 8;
    g_MagicRock.model = g_MagicRockModels[effect->kind];
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRock, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy -= 400;
        effect->angle += 256;
        if (++effect->frame == 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawStone(void) {
    MagicWaveEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicStone.frameIndex = effect->kind;
    g_MagicStone.color.r = g_MagicStone.color.g = g_MagicStone.color.b = 128 - effect->frame * 8;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicStone, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy -= 300;
        if (++effect->frame == 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Spreads from the ground up and throws stones, rocks and hits around.
void MagicDrawWave(void) {
    MATRIX view;
    MATRIX matrix;
    MagicWaveEffect* effect = CURRENT_EFFECT;
    MagicWaveEffect* child;
    s16 radius;
    s16 angle;
    s16 i;

    g_MagicWaveRotation.vx = 0;
    g_MagicWaveRotation.vy = effect->frame << 6;
    g_MagicWaveRotation.vz = 0;
    RotMatrixYXZ(&g_MagicWaveRotation, &matrix);
    g_MagicWaveScale.vx = g_MagicWaveScale.vy = g_MagicWaveScale.vz = effect->frame * 2000;
    ScaleMatrix(&matrix, &g_MagicWaveScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicWave.color = 128 - effect->frame * 6;
    g_MagicWave.model = g_MagicWaveModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWave, g_cDb->ot, 12, g_MagicPrimBuffer);
    RotMatrix(&g_MagicWaveRotation, &matrix);
    g_MagicWaveScale.vx = g_MagicWaveScale.vy = g_MagicWaveScale.vz = effect->frame * 800;
    ScaleMatrix(&matrix, &g_MagicWaveScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = 0;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicWave.color = 128 - effect->frame * 6;
    g_MagicWave.model = g_MagicWaveGroundModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWave, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        radius = effect->frame * 240;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStone)];
        for (i = 0; i < 2; i++) {
            angle = rand() % 4096;
            child->pos.vx = (rcos(angle) * radius) >> 12;
            child->pos.vz = (rsin(angle) * radius) >> 12;
            child->pos.vy = 0;
            child->kind = rand() % 16;
        }
        if (effect->frame % 2 == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRock)];
            angle = rand() % 4096;
            child->pos.vx = (rcos(angle) * radius) >> 12;
            child->pos.vz = (rsin(angle) * radius) >> 12;
            child->pos.vy = 0;
            child->kind = rand() % 4;
            child->angle = rand() % 4096;
        }
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpactExact)];
            angle = rand() % 4096;
            child->pos.vx = (rcos(angle) * radius) >> 12;
            child->pos.vz = (rsin(angle) * radius) >> 12;
            child->pos.vy = 0;
        }
        if (++effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
