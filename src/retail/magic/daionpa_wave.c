//! PSYQ=3.3 CC1=2.6.3
#include "daionpa.h"

extern s16 g_MagicWaveLevel;
extern VECTOR g_MagicWaveScale;
extern ModelRenderDesc g_MagicWave;

#ifndef WAVE_FADE
#define WAVE_FADE 256 // how much darker it is for each step of the level
#define WAVE_OFFSET s32
#endif

extern WAVE_OFFSET g_MagicOffsetX; // the centre of the projection, to put it back
extern WAVE_OFFSET g_MagicOffsetY;

#define WAVE_FRAMES 30
#define WAVE_FADE_FRAMES 8

#ifdef RETAIL_JP
#define WAVE_TILT 0x420
#define WAVE_Y -400
#else
#define WAVE_TILT 0x400
#define WAVE_Y 0
#endif

// Rings that grow in the middle of the screen, wherever the camera looks. The first release puts them higher instead
// of moving the centre of the projection.
void MagicDrawScreenWave(void) {
    MATRIX matrix;
    MATRIX view; // unused: left over, MagicDrawBall in lasboss_start.c keeps the matrix with the camera in it
    SVECTOR rotation;
    MagicSonicEffect* effect = CURRENT_EFFECT;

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
    g_MagicWave.color = 0x1000 - g_MagicWaveLevel * WAVE_FADE;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWave, g_cDb->ot, 12, g_MagicPrimBuffer);
#ifndef RETAIL_JP
    SetGeomOffset(g_MagicOffsetX, g_MagicOffsetY);
#endif
    if (!g_BattlePaused) {
        if (effect->frame < WAVE_FADE_FRAMES) {
            g_MagicWaveLevel++;
        }
        if (effect->frame >= WAVE_FRAMES - WAVE_FADE_FRAMES + 1) {
            g_MagicWaveLevel--;
        }
        if (++effect->frame == WAVE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
