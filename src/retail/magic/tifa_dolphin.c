//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define MODEL_DESC ((ModelRenderDesc*)0x1F800000)

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad04[4];
    s16 length;
    s16 pad0E[3];
    s16 target;
    s16 pad16;
    s16 duration;
    s16 pad1A[3];
} TifaDolphinEffect;

extern TifaDolphinEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicDolphinOrigin;
extern VECTOR g_MagicDolphinRefDir;
extern SVECTOR g_MagicDolphinTop;
extern SVECTOR g_MagicDolphinBottom;
extern s32 g_MagicDolphinModel[];

s32 MagicVectorAngle(VECTOR* a, VECTOR* b, VECTOR* axis);
void MagicAxisRotation(s32 angle, MATRIX* m, VECTOR* axis);

void MagicDrawDolphinJet(void) {
    SVECTOR rot;
    MATRIX mat;
    MATRIX alignMat;
    VECTOR scale;
    VECTOR dir;
    VECTOR axis;
    SVECTOR pos;
    TifaDolphinEffect* effect = CURRENT_EFFECT;
    s32 half;

    pos = g_BattleModels[effect->target].rootTrans;
    dir.vx = g_MagicDolphinOrigin.vx - g_BattleModels[effect->target].rootTrans.vx;
    dir.vy = g_MagicDolphinOrigin.vy - g_BattleModels[effect->target].rootTrans.vy;
    dir.vz = g_MagicDolphinOrigin.vz - g_BattleModels[effect->target].rootTrans.vz;
    VectorNormal(&dir, &dir);
    MagicAxisRotation(MagicVectorAngle(&g_MagicDolphinRefDir, &dir, &axis), &alignMat, &axis);

    half = (s16)(effect->length / 3) * 2;
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = 0;
    RotMatrix(&rot, &mat);
    mat.t[0] = pos.vx + ((half * dir.vx) >> 12);
    mat.t[1] = pos.vy + ((half * dir.vy) >> 12) - g_MagicDolphinTop.vy + g_MagicDolphinBottom.vy;
    mat.t[2] = pos.vz + ((half * dir.vz) >> 12);
    MulMatrix2(&alignMat, &mat);
    scale.vx = scale.vy = scale.vz = (effect->length << 12) / 840;
    ScaleMatrix(&mat, &scale);
    CompMatrix(&g_BattleWorldView.m, &mat, &mat);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);
    MODEL_DESC->model = g_MagicDolphinModel;
    MODEL_DESC->flags = MODEL_SEMI_TRANS;
    MODEL_DESC->uvOffset = 0;
    MODEL_DESC->color = 0x80;
    MODEL_DESC->tpage = 0x20;
    MODEL_DESC->clut = (effect->frame & 1) << 6;
    g_MagicPrimBuffer = BattleModelAddPrims(MODEL_DESC, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
