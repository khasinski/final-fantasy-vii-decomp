//! PSYQ=3.3 CC1=2.6.3
#include "tupon.h"

typedef struct {
    s16 modelIdx;
    s16 frame;
    SVECTOR pos;
    s16 pad0C;
    s16 velY;
    s16 pad10[2];
    u8 rotX;
    u8 rotY;
    u8 rotZ;
    u8 pad17;
    s16 scale;
    s16 color;
    s16 pad1C[2];
} TuponDebrisEffect;

extern TuponDebrisEffect g_BattleEffectSlots[];

void MagicDrawDebrisModel(MATRIX* mat, s32 index, s32 uvOffset) {
    g_MagicDebrisModel.uvOffset = uvOffset;
    g_MagicDebrisModel.model = g_MagicDebrisModels[index];
    SetRotMatrix(mat);
    SetTransMatrix(mat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicDebrisModel, g_cDb->ot, 12, g_BattlePrim);
}

void MagicUpdateDebrisRock(void) {
    TuponDebrisEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 scale;

    g_MagicDebrisWork->rot.vx = slot->rotX << 4;
    g_MagicDebrisWork->rot.vy = slot->rotY << 4;
    g_MagicDebrisWork->rot.vz = slot->rotZ << 4;
    RotMatrixYXZ(&g_MagicDebrisWork->rot, &g_MagicDebrisWork->mat);
    g_MagicDebrisWork->mat.t[0] = slot->pos.vx;
    g_MagicDebrisWork->mat.t[1] = slot->pos.vy;
    g_MagicDebrisWork->mat.t[2] = slot->pos.vz;
    scale = slot->scale;
    g_MagicDebrisWork->scale.vx = g_MagicDebrisWork->scale.vy = g_MagicDebrisWork->scale.vz = scale;
    ScaleMatrix(&g_MagicDebrisWork->mat, &g_MagicDebrisWork->scale);
    CompMatrix(&g_MagicView, &g_MagicDebrisWork->mat, &g_MagicDebrisWork->mat);
    MagicDrawDebrisModel(&g_MagicDebrisWork->mat, slot->modelIdx, slot->color);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= 15) {
            slot->modelIdx = -1;
        } else {
            slot->pos.vy += slot->velY;
            slot->rotX += 1;
            slot->rotY += 16;
            slot->rotZ += 32;
        }
    }
}
