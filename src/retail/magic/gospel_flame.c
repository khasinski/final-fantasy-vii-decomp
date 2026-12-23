//! PSYQ=3.3 CC1=2.6.3
#include "gospel.h"

typedef struct {
    VECTOR scale;
    MATRIX matrix;
} MagicShaftWork;

extern ModelRenderDesc g_MagicShaft;
extern MagicShaftWork* g_MagicShaftWork;

void MagicDrawFlame(void);

void MagicDrawShaft(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;
    s32 frame;

    g_MagicShaftWork->scale.vy = g_MagicShaftWork->scale.vz = 0x1000;
    frame = effect->frame;
    if (frame < 5) {
        g_MagicShaftWork->scale.vx = (frame * 0x1000 / 5) * 0x1000 >> 12;
        g_MagicShaft.color = 0;
    } else if ((frame -= 5) < 5) {
        g_MagicShaftWork->scale.vx = 0x1000;
        g_MagicShaft.color = frame * 0x1000 / 5;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    RotMatrixYXZ(&effect->angles, &g_MagicShaftWork->matrix);
    g_MagicShaftWork->matrix.t[0] = effect->pos.vx;
    g_MagicShaftWork->matrix.t[1] = effect->pos.vy;
    g_MagicShaftWork->matrix.t[2] = effect->pos.vz;
    ScaleMatrix(&g_MagicShaftWork->matrix, &g_MagicShaftWork->scale);
    CompMatrix(&g_MagicView, &g_MagicShaftWork->matrix, &g_MagicShaftWork->matrix);
    SetRotMatrix(&g_MagicShaftWork->matrix);
    SetTransMatrix(&g_MagicShaftWork->matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShaft, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicAddShafts(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;
    MagicGospelEffect* shaft;
    s32 angle;
    s32 i;

    if (!g_BattlePaused) {
        for (i = 0; i < 1; i++) {
            shaft = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShaft)];
            angle = rand() & 0xFFF;
            shaft->pos.vx = rsin(angle) * 500 >> 12;
            shaft->pos.vy = -10000;
            shaft->pos.vz = rcos(angle) * 500 >> 12;
            shaft->angles.vx = 0x200;
            shaft->angles.vy = angle;
            shaft->angles.vz = 0;
        }
        effect->frame++;
        if (effect->frame >= 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
