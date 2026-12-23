//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

void MagicDrawGroundWave(void) {
    MATRIX mat;

    g_MagicWaveMat.m[0][0] = g_MagicWaveMat.m[2][2] = g_MagicPlace.m[0][0];
    if (g_MagicPlaceAngle.vy) {
        g_MagicWaveMat.t[2] = g_MagicPlace.t[2];
    } else {
        g_MagicWaveMat.t[2] = -g_MagicPlace.t[2];
    }
    CompMatrix(&g_MagicWaveBaseMat, &g_MagicWaveMat, &mat);
    MagicRenderStageToRect(&mat, &g_MagicWaveRect);
}
