//! PSYQ=3.3 CC1=2.6.3
#include "jammer.h"

extern s16 g_MagicWaveLevel;
extern VECTOR g_MagicWaveScale;
extern ModelRenderDesc g_MagicWave;
extern s16 g_MagicOffsetX;
extern s16 g_MagicOffsetY;

#define WAVE_FRAMES 30
#define WAVE_FADE 8

#ifdef RETAIL_JP
#define WAVE_TILT 0x420
#define WAVE_Y -400
#else
#define WAVE_TILT 0x400
#define WAVE_Y 0
#endif

// Turns and widens in the middle of the screen. The first release puts it higher instead of moving the centre of the
// projection.
void MagicDrawWave(void) {
    MATRIX matrix;
    MATRIX view; // unused: left over, MagicDrawBall in lasboss_start.c keeps the matrix with the camera in it
    SVECTOR rotation;
    MagicJammerEffect* effect = CURRENT_EFFECT;

#ifndef RETAIL_JP
    ReadGeomOffset(&g_MagicOffsetX, &g_MagicOffsetY);
    SetGeomOffset(160, 100);
#endif
    g_MagicWaveScale.vy = effect->frame * 300 + 0x2000;
    rotation.vx = WAVE_TILT;
    rotation.vy = effect->frame << 5;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    ScaleMatrix(&matrix, &g_MagicWaveScale);
    matrix.t[0] = 0;
    matrix.t[1] = WAVE_Y;
    matrix.t[2] = 8000;
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    g_MagicWave.color = 0x1000 - g_MagicWaveLevel * 512;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWave, g_cDb->ot, 12, g_MagicPrimBuffer);
#ifndef RETAIL_JP
    SetGeomOffset(g_MagicOffsetX, g_MagicOffsetY);
#endif
    if (!g_BattlePaused) {
        if (effect->frame < WAVE_FADE) {
            g_MagicWaveLevel++;
        }
        if (effect->frame >= WAVE_FRAMES - WAVE_FADE + 1) {
            g_MagicWaveLevel--;
        }
        if (++effect->frame == WAVE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
