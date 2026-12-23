//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define DRAW_CTX ((TifaDrawCtx*)0x1F800000)

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 velX;
    s16 velY;
    s16 velZ;
    s16 accelY;
    s16 scale;
    s16 pad16;
    s16 rotX;
    s16 rotXVel;
    s16 duration;
    s16 fadeStart;
} TifaRockEffect;

extern TifaRockEffect g_BattleEffectSlots[];
extern s32 g_MagicCaster;
extern u8* g_MagicRockFrames[];
extern s32 g_MagicRockModel[];

void* MagicDrawG3Model(TifaDrawCtx* ctx, s32 depthCue);

void MagicDrawMeteorRock(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    TifaRockEffect* effect = CURRENT_EFFECT;
    TifaDrawCtx* ctx;
    s32 frameIdx;
    s32 cue;

    rot.vx = effect->rotX;
    rot.vy = g_BattleModels[g_MagicCaster].rootRot.vy + 0x800;
    rot.vz = 0;
    RotMatrixYXZ(&rot, &mat);
    mat.t[0] = effect->pos.vx;
    mat.t[1] = effect->pos.vy;
    mat.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&mat, &scale);
    CompMatrix(&g_BattleWorldView.m, &mat, &mat);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);
    frameIdx = effect->frame;
    if (frameIdx > 12) {
        frameIdx = 12;
    }
    ctx = DRAW_CTX;
    ctx->vertices = g_MagicRockFrames[frameIdx];
    ctx->model = g_MagicRockModel;
    ctx->ot = g_cDb->ot;
    ctx->otShift = 12;
    ctx->prim = g_MagicPrimBuffer;
    if (effect->frame >= effect->fadeStart) {
        cue = (0x1000 / (effect->duration - effect->fadeStart)) * (effect->frame - effect->fadeStart);
    } else {
        cue = 0;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = MagicDrawG3Model(ctx, cue);
    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velX;
        effect->pos.vy += effect->velY;
        effect->pos.vz += effect->velZ;
        effect->velY += effect->accelY;
        if (effect->velY > 0) {
            effect->velY >>= 2;
        }
        effect->accelY += effect->accelY / 14;
        if (effect->frame >= 8) {
            effect->rotX += effect->rotXVel;
            effect->rotXVel += 5;
        }
        effect->frame++;
    }
}
