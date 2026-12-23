//! PSYQ=3.3 CC1=2.6.3
#include "gospel.h"

typedef struct {
    VECTOR scale;
    MATRIX matrix;
} MagicColumnWork;

extern ModelRenderDesc g_MagicColumn;
extern MagicColumnWork* g_MagicColumnWork;
extern s32 g_MagicColumnAngle;

void MagicDrawColumn(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;
    s32 frame;

    g_MagicColumnWork->scale.vy = g_MagicColumnWork->scale.vz = 0x2000;
    frame = effect->frame;
    if (frame < 5) {
        frame = frame * 0x1000 / 5;
        g_MagicColumnWork->scale.vx = frame * 0x3000 >> 12;
        g_MagicColumn.color = 0;
    } else if ((frame -= 5) < 10) {
        g_MagicColumnWork->scale.vx = 0x3000;
        frame = frame * 0x1000 / 10;
        g_MagicColumn.color = frame;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    RotMatrixYXZ(&effect->angles, &g_MagicColumnWork->matrix);
    g_MagicColumnWork->matrix.t[0] = effect->pos.vx;
    g_MagicColumnWork->matrix.t[1] = effect->pos.vy;
    g_MagicColumnWork->matrix.t[2] = effect->pos.vz;
    ScaleMatrix(&g_MagicColumnWork->matrix, &g_MagicColumnWork->scale);
    CompMatrix(&g_MagicView, &g_MagicColumnWork->matrix, &g_MagicColumnWork->matrix);
    SetRotMatrix(&g_MagicColumnWork->matrix);
    SetTransMatrix(&g_MagicColumnWork->matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicColumn, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// One a frame, each at least a quarter of the circle further.
void MagicAddColumns(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;
    MagicGospelEffect* column;
    s32 count;

    if (!g_BattlePaused) {
        for (count = ((effect->frame * 256) & 0xFF) + 256; count >= 256;) {
            count -= 256;
            column = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawColumn)];
            g_MagicColumnAngle += (rand() & 0x7FF) + 1024;
            column->pos.vx = rsin(g_MagicColumnAngle) * 500 >> 12;
            column->pos.vy = -7500;
            column->pos.vz = rcos(g_MagicColumnAngle) * 500 >> 12;
            column->angles.vx = 192;
            column->angles.vy = g_MagicColumnAngle;
            column->angles.vz = 0;
        }
        effect->frame++;
        if (effect->frame >= 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
