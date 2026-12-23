//! PSYQ=3.3 CC1=2.6.3
// nadare 0x19cc: a copy of the frame is missing
#include "nadare.h"

extern VECTOR g_MagicWaveScale;
extern ModelRenderDesc g_MagicWave;
extern SVECTOR g_BattleCameraTarget;

// The wave of snow that runs over the targets.
void MagicDrawWave(void) {
    MATRIX matrix;
    MATRIX unused;
    SVECTOR unusedAngles;
    SVECTOR angles;
    SVECTOR unusedOffset;
    MagicAvalancheEffect* effect = CURRENT_EFFECT;
    MagicAvalancheEffect* snow;
    s16 i;

    angles.vx = angles.vz = 0;
    angles.vy = g_MagicSide * -0x400;
    RotMatrixYXZ(&angles, &matrix);
    ScaleMatrix(&matrix, &g_MagicWaveScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicWave.color = effect->frame < 42 ? 0x80 : (WAVE_FRAMES - effect->frame) * 0x10;
    g_MagicWave.flags = g_MagicWave.color != 0x80 ? 8 : 0;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWave, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        g_MagicWaveScale.vx += 300;
        g_MagicWaveScale.vy += 400;
        if (effect->frame < 15) {
            for (i = 0; i < 6; i++) {
                snow = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSnow)];
                snow->pos.vx = rand() % 0x4000 - 0x2000;
                snow->pos.vz = effect->pos.vz;
                snow->pos.vy = 0;
            }
        }
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vz -= g_MagicSide * 15;
        g_BattleCameraTarget.vy += 0x40 - (s16)(effect->frame % 2) * 0x80;
        effect->frame++;
        if (effect->frame == WAVE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
