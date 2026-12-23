//! PSYQ=3.3 CC1=2.6.3
#include "brizag2.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[2];
    s16 scale;
    s16 growth;
    s16 height;
    s16 fall;
    s16 pad18[4];
} MagicIceEffect;

extern MagicIceEffect g_BattleEffectSlots[];
extern s32 g_MagicCrystal[];
extern s32 g_MagicRock[];
extern MagicShard g_MagicCrystalShards[];
extern MagicShard g_MagicRockShards[];

// Grows out of the ground, and breaks.
void MagicDrawCrystal(void) {
    SVECTOR angles;
    MATRIX matrix;
    VECTOR scale;
    MagicIceEffect* effect = CURRENT_EFFECT;

    angles.vx = 0;
    angles.vy = 0;
    angles.vz = 0;
    RotMatrix(&angles, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    ICE_WORK->model = g_MagicCrystal;
    ICE_WORK->otLen = 12;
    ICE_WORK->ot = g_cDb->ot;
    ICE_WORK->prim = g_MagicPrimBuffer;
    ICE_WORK->depthCue = 0;
    SetFarColor(0, 0, 0);
    if (effect->frame < 36) {
        CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        g_MagicPrimBuffer = MagicAddIce(ICE_WORK, 0);
    } else {
        CompMatrix(&g_BattleWorldView.m, &matrix, &ICE_WORK->view);
        ICE_WORK->shards = g_MagicCrystalShards;
        g_MagicPrimBuffer = MagicAddShards(ICE_WORK, 0);
    }
    if (effect->frame >= 50) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 18) {
            effect->scale += effect->growth;
        }
        effect->frame++;
    }
}

// Falls on it, and breaks too.
void MagicDrawRock(void) {
    SVECTOR angles;
    MATRIX matrix;
    VECTOR scale;
    MagicIceEffect* effect = CURRENT_EFFECT;

    angles.vx = 0;
    angles.vy = 0;
    angles.vz = 0;
    RotMatrix(&angles, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy + effect->height;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    ICE_WORK->model = g_MagicRock;
    ICE_WORK->otLen = 12;
    ICE_WORK->ot = g_cDb->ot;
    ICE_WORK->prim = g_MagicPrimBuffer;
    ICE_WORK->depthCue = 0;
    SetFarColor(0, 0, 0);
    if (effect->frame < 2) {
        CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        g_MagicPrimBuffer = MagicAddIce(ICE_WORK, 0);
    } else {
        CompMatrix(&g_BattleWorldView.m, &matrix, &ICE_WORK->view);
        ICE_WORK->shards = g_MagicRockShards;
        g_MagicPrimBuffer = MagicAddShards(ICE_WORK, 0);
    }
    if (effect->frame >= 16) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 2) {
            effect->height += effect->fall;
        }
        effect->frame++;
    }
}
