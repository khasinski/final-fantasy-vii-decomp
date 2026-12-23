//! PSYQ=3.3 CC1=2.6.3
#include "freeze.h"

extern SpriteRenderDesc g_MagicFlake;
extern ModelRenderDesc g_MagicIce;
extern MATRIX g_MagicIceMatrix;

extern ModelRenderDesc g_MagicFlare;
extern MATRIX g_MagicFlareMatrix;

// Sinks for 25 frames of the attack, then rushes to its centre.
void MagicDrawFlake(void) {
    MagicFreezeEffect* effect = CURRENT_EFFECT;
    s32 frame;

    if (effect->frame < 5) {
        g_MagicFlake.color.r = g_MagicFlake.color.g = g_MagicFlake.color.b = (effect->frame << 7) / 5;
    } else {
        g_MagicFlake.color.r = g_MagicFlake.color.g = g_MagicFlake.color.b = 128;
    }
    frame = effect->frame + effect->startFrame;
    if (frame < 25) {
        if (!g_BattlePaused) {
            effect->pos.vy += (rsin((effect->frame << 12) / 40) * 70) >> 12;
        }
    } else {
        frame -= 25;
        if (frame < 5) {
            if (frame == 0) {
                effect->velocity.vx = (g_MagicCenter.vx - effect->pos.vx) / 5;
                effect->velocity.vy = (g_MagicCenter.vy - effect->pos.vy) / 5;
                effect->velocity.vz = (g_MagicCenter.vz - effect->pos.vz) / 5;
            }
            if (!g_BattlePaused) {
                effect->pos.vx += effect->velocity.vx;
                effect->pos.vy += effect->velocity.vy;
                effect->pos.vz += effect->velocity.vz;
            }
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlake, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicSpawnFlakes(void) {
    MagicFreezeEffect* effect = CURRENT_EFFECT;
    MagicFreezeEffect* child;
    MATRIX* matrix;
    SVECTOR* vector;
    VECTOR* pos;
    s32* flag;
    s32 distance;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    matrix = SCRATCH_MATRIX;
    vector = (SVECTOR*)0x1F800020;
    pos = (VECTOR*)0x1F800028;
    flag = (s32*)0x1F800038;
    for (i = 0; i < 3; i++) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlake)];
        child->startFrame = effect->frame;
        distance = rand() % 3000 + 2000;
        vector->vx = 0;
        vector->vy = rand() & 0xFFF;
        vector->vz = 0x100 - rand() % 2560;
        RotMatrixYXZ(vector, matrix);
        matrix->t[0] = g_MagicCenter.vx;
        matrix->t[1] = g_MagicCenter.vy;
        matrix->t[2] = g_MagicCenter.vz;
        SetRotMatrix(matrix);
        SetTransMatrix(matrix);
        vector->vx = distance;
        vector->vy = 0;
        vector->vz = 0;
        RotTrans(vector, pos, flag);
        child->pos.vx = pos->vx;
        child->pos.vy = pos->vy;
        child->pos.vz = pos->vz;
        child->scale = rand() % 3328 + 0x500;
    }
    if (++effect->frame >= 20) {
        effect->startFrame = EFFECT_DONE;
    }
}

// Appears out of a light and fades away.
void MagicDrawIce(void) {
    MATRIX* matrix = SCRATCH_MATRIX;
    MagicFreezeEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < 5) {
        g_MagicIce.flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        g_MagicIce.color = -(frame << 12) / 5 + 0x1000;
    } else {
        frame -= 5;
        if (frame < 40) {
            g_MagicIce.flags = MODEL_DEPTH_CUE;
            g_MagicIce.color = 0;
        } else {
            frame -= 40;
            if (frame < 15) {
                g_MagicIce.flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
                g_MagicIce.color = (frame << 12) / 15;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    g_MagicIceMatrix.t[0] = effect->pos.vx;
    g_MagicIceMatrix.t[1] = effect->pos.vy;
    g_MagicIceMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicIceMatrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicIce, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// A flash in front of the scene where the ice appears. It always faces the screen.
void MagicDrawFlare(void) {
    MagicFreezeEffect* effect = CURRENT_EFFECT;
    DVECTOR screen;
    s32 depth;
    s32 flag;
    s32 x;
    s32 y;
    s32 frame = effect->frame;
    s32 scale;

    if (frame < 4) {
        g_MagicFlare.color = 0;
        scale = frame * 0x440 + 0x400;
    } else {
        frame -= 4;
        if (frame < 4) {
            g_MagicFlare.color = frame << 10;
            scale = 0x1500;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTransPers(&effect->pos, (s32*)&screen, &depth, &flag);
    ReadGeomOffset(&x, &y);
    g_MagicFlareMatrix.t[0] = (screen.vx - x) << 5;
    g_MagicFlareMatrix.t[1] = (screen.vy - y) << 5;
    g_MagicFlareMatrix.t[2] = ReadGeomScreen() << 5;
    g_MagicFlareMatrix.m[0][0] = g_MagicFlareMatrix.m[1][1] = g_MagicFlareMatrix.m[2][2] = scale;
    SetRotMatrix(&g_MagicFlareMatrix);
    SetTransMatrix(&g_MagicFlareMatrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicFlare, &g_cDb->otFront[1], 0, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
