//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

void MagicDrawGroundWave(void) {
    MATRIX mat;

    g_MagicWaveMat.m[0][0] = g_MagicWaveMat.m[2][2] = g_MagicWaveScale;
    if (g_MagicWaveFlip) {
        g_MagicWaveMat.t[2] = g_MagicWaveZ;
    } else {
        g_MagicWaveMat.t[2] = -g_MagicWaveZ;
    }
    CompMatrix(&g_MagicWaveBaseMat, &g_MagicWaveMat, &mat);
    MagicRenderStageToRect(&mat, &g_MagicStageRect);
}
