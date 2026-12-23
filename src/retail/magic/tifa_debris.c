//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define MODEL_DESC ((ModelRenderDesc*)0x1F800000)

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 posX;
    s16 posY;
    s16 posZ;
    s16 shadowRotY;
    s16 rotX;
    s16 velY;
    s16 rotZ;
    s16 accelY;
    s16 scale;
    s16 rotXVel;
    s16 modelIdx;
    s16 rotZVel;
    s16 duration;
    s16 pad1E;
} TifaDebrisEffect;

extern TifaDebrisEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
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
    mat.t[0] = effect->posX;
    mat.t[1] = effect->posY;
    mat.t[2] = effect->posZ;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&mat, &scale);
    CompMatrix(&g_BattleWorldView.m, &mat, &mat);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);
    MODEL_DESC->model = g_MagicDebrisModels[effect->modelIdx];
    MODEL_DESC->flags = MODEL_DEPTH_CUE;
    MODEL_DESC->uvOffset = 0;
    MODEL_DESC->color = 0;
    MODEL_DESC->tpage = 0x20;
    MODEL_DESC->clut = 0;
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(MODEL_DESC, g_cDb->ot, 12, g_MagicPrimBuffer);

    if (g_dbIndex == 0) {
        limit = 0x168000;
    } else {
        limit = 0x184000;
    }
    limit += 0x1B000;
    if (((s32)g_BattlePrim & 0x7FFFFFFF) < (s32)limit) {
        rot.vx = 0;
        rot.vy = effect->shadowRotY;
        rot.vz = 0;
        RotMatrix(&rot, &shadowMat);
        shadowMat.t[0] = effect->posX;
        shadowMat.t[1] = 0;
        shadowMat.t[2] = effect->posZ;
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
        MODEL_DESC->model = g_MagicDebrisModels[effect->modelIdx];
        MODEL_DESC->flags = MODEL_DEPTH_CUE;
        MODEL_DESC->uvOffset = 0;
        MODEL_DESC->color = 0x1000;
        MODEL_DESC->tpage = 0x20;
        MODEL_DESC->clut = 0;
        SetFarColor(0, 0, 0);
        g_BattlePrim = BattleModelAddPrims(MODEL_DESC, g_cDb->ot, 12, g_BattlePrim);
    }
    if (effect->posY > 0) {
        effect->startFrame = EFFECT_DONE;
    }
    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->posY += effect->velY;
        effect->velY += effect->accelY;
        effect->accelY += effect->accelY >> 4;
        effect->rotX += effect->rotXVel;
        effect->rotZ += effect->rotZVel;
        effect->frame++;
    }
}
