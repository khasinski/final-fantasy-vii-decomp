//! PSYQ=3.3 CC1=2.6.3
#include "jammer.h"

extern s16 g_MagicWaveLevel;
extern VECTOR g_MagicWaveScale;
extern ModelRenderDesc g_MagicWave;
extern s16 g_MagicOffsetX;
extern s16 g_MagicOffsetY;

// Turns and widens in the middle of the screen.
void MagicDrawWave(void) {
    MATRIX matrix;
    MATRIX unused;
    SVECTOR rotation;
    MagicJammerEffect* effect = CURRENT_EFFECT;

    ReadGeomOffset(&g_MagicOffsetX, &g_MagicOffsetY);
    SetGeomOffset(160, 100);
    g_MagicWaveScale.vy = effect->frame * 300 + 0x2000;
    rotation.vx = 0x400;
    rotation.vy = effect->frame << 5;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    ScaleMatrix(&matrix, &g_MagicWaveScale);
    matrix.t[0] = 0;
    matrix.t[1] = 0;
    matrix.t[2] = 8000;
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    g_MagicWave.color = 0x1000 - g_MagicWaveLevel * 512;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWave, g_cDb->ot, 12, g_MagicPrimBuffer);
    SetGeomOffset(g_MagicOffsetX, g_MagicOffsetY);
    if (!g_BattlePaused) {
        if (effect->frame < 8) {
            g_MagicWaveLevel++;
        }
        if (effect->frame >= 23) {
            g_MagicWaveLevel--;
        }
        if (++effect->frame == 30) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
