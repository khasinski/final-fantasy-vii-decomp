//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

extern TifaDebrisEffect g_BattleEffectSlots[];
extern s32* g_MagicDebrisModels[];

void MagicDrawDebrisRock(void) {
    SVECTOR rot;
    MATRIX mat;
    MATRIX shadowMat;
    VECTOR scale;
    TifaDebrisEffect* effect = CURRENT_EFFECT;
    u32 limit;
    s32 s;

    rot.vx = effect->rotX;
    rot.vy = 0;
    rot.vz = effect->rotZ;
    RotMatrix(&rot, &mat);
    mat.t[0] = effect->pos.vx;
    mat.t[1] = effect->pos.vy;
    mat.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&mat, &scale);
    CompMatrix(&g_BattleWorldView.m, &mat, &mat);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);
    SET_MODEL_DESC(g_MagicDebrisModels[effect->model], MODEL_DEPTH_CUE, 0, 0x20, 0);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);

    if (g_dbIndex == 0) {
        limit = 0x168000;
    } else {
        limit = 0x184000;
    }
    limit += 0x1B000;
    if (((s32)g_BattlePrim & 0x7FFFFFFF) < (s32)limit) {
        rot.vx = 0;
        rot.vy = effect->pos.pad;
        rot.vz = 0;
        RotMatrix(&rot, &shadowMat);
        shadowMat.t[0] = effect->pos.vx;
        shadowMat.t[1] = 0;
        shadowMat.t[2] = effect->pos.vz;
        if (effect->frame < effect->duration - 4) {
            s = effect->scale;
        } else {
            s = effect->scale - (effect->scale / 4) * (effect->frame - (effect->duration - 4));
        }
        scale.vx = scale.vz = s;
        scale.vy = 0;
        ScaleMatrix(&shadowMat, &scale);
        CompMatrix(&g_BattleWorldView.m, &shadowMat, &shadowMat);
        SetRotMatrix(&shadowMat);
        SetTransMatrix(&shadowMat);
        SET_MODEL_DESC(g_MagicDebrisModels[effect->model], MODEL_DEPTH_CUE, 0x1000, 0x20, 0);
        SetFarColor(0, 0, 0);
        g_BattlePrim = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_BattlePrim);
    }
    if (effect->pos.vy > 0) {
        effect->startFrame = EFFECT_DONE;
    }
    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vy += effect->velY;
        effect->velY += effect->accelY;
        effect->accelY += effect->accelY >> 4;
        effect->rotX += effect->rotXVel;
        effect->rotZ += effect->rotZVel;
        effect->frame++;
    }
}
