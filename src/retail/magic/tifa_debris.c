//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

extern s32* g_MagicDebrisModels[];

#define SHADOW_SHRINK_FRAMES 4 // at the end

// BATTLE_PRIMS_0 and _1 of battle_private.h, where the primitives of the battle for both pictures begin, as physical
// addresses. Each has 0x1C000 bytes; the shadows are left out when they are nearly full.
#define PHYSICAL_PRIMS_0 0x168000
#define PHYSICAL_PRIMS_1 0x184000
#define SHADOW_PRIMS_LIMIT 0x1B000

// A rock of Final Heaven, with its shadow: the same model again, flat and black.
void MagicDrawDebrisRock(void) {
    SVECTOR rot;
    MATRIX mat;
    MATRIX shadowMat;
    VECTOR scale;
    TifaDebrisEffect* effect = &CURRENT_EFFECT->rock;
    s32 limit;
    s32 s;

    rot.vx = effect->rotX;
    rot.vy = 0;
    rot.vz = effect->rotZ;
    PLACE_MODEL(rot, mat, scale, effect->pos, effect->scale);
    SET_MODEL_DESC(SCRATCH_MODEL, g_MagicDebrisModels[effect->model], MODEL_DEPTH_CUE, 0, BLEND_ADD, 0);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_CurrentDb->ot, 12, g_MagicPrimBuffer);

    if (g_DbIndex == 0) {
        limit = PHYSICAL_PRIMS_0;
    } else {
        limit = PHYSICAL_PRIMS_1;
    }
    limit += SHADOW_PRIMS_LIMIT;
    if (((s32)g_BattlePrim & 0x7FFFFFFF) < limit) {
        rot.vx = 0;
        rot.vy = effect->pos.pad;
        rot.vz = 0;
        RotMatrix(&rot, &shadowMat);
        shadowMat.t[0] = effect->pos.vx;
        shadowMat.t[1] = 0;
        shadowMat.t[2] = effect->pos.vz;
        if (effect->frame < effect->duration - SHADOW_SHRINK_FRAMES) {
            s = effect->scale;
        } else {
            s = effect->scale -
                (effect->scale / SHADOW_SHRINK_FRAMES) * (effect->frame - (effect->duration - SHADOW_SHRINK_FRAMES));
        }
        scale.vx = scale.vz = s;
        scale.vy = 0;
        ScaleMatrix(&shadowMat, &scale);
        CompMatrix(&g_BattleWorldView.m, &shadowMat, &shadowMat);
        SetRotMatrix(&shadowMat);
        SetTransMatrix(&shadowMat);
        SET_MODEL_DESC(SCRATCH_MODEL, g_MagicDebrisModels[effect->model], MODEL_DEPTH_CUE, 0x1000, BLEND_ADD, 0);
        SetFarColor(0, 0, 0);
        g_BattlePrim = BattleModelAddPrims(SCRATCH_MODEL, g_CurrentDb->ot, 12, g_BattlePrim);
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
