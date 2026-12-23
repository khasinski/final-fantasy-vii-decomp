//! PSYQ=3.3 CC1=2.6.3
#include "titan.h"

extern ModelRenderDesc g_MagicRock;

#define ROCK_ANGLES ((SVECTOR*)0x1F800000)
#define ROCK_MATRIX ((MATRIX*)0x1F800008)
#define ROCK_SCALE ((VECTOR*)0x1F800028)

// Tumbles, bounces off the ground and fades.
void MagicDrawRock(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    SVECTOR* angles = ROCK_ANGLES;
    MATRIX* matrix = ROCK_MATRIX;
    VECTOR* scale = ROCK_SCALE;
    s32 frame;

    if (!g_BattlePaused) {
        effect->angles[0] += effect->spin[0];
        effect->angles[1] += effect->spin[1];
        effect->angles[2] += effect->spin[2];
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        if (effect->pos.vy > 0) {
            effect->pos.vy = -effect->pos.vy;
            effect->velocity.vy = -effect->velocity.vy >> 2;
        }
        effect->velocity.vy += 20;
    }
    frame = effect->frame;
    if (frame < 10) {
        g_MagicRock.flags = MODEL_DEPTH_CUE;
        g_MagicRock.color = 0;
    } else if ((frame -= 10) < 5) {
        g_MagicRock.flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        g_MagicRock.color = frame * 0x800 / 5 + 0x800;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    angles->vx = effect->angles[0] * 16;
    angles->vy = effect->angles[1] * 16;
    angles->vz = effect->angles[2] * 16;
    RotMatrixYXZ(angles, matrix);
    scale->vx = scale->vy = scale->vz = effect->scale;
    ScaleMatrix(matrix, scale);
    matrix->t[0] = effect->pos.vx;
    matrix->t[1] = effect->pos.vy;
    matrix->t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, matrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicRock, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
