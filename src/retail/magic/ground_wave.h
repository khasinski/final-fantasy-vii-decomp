#ifndef MAGIC_GROUND_WAVE_H
#define MAGIC_GROUND_WAVE_H

#include "effect.h"

// The wave over the ground of a summon (kujata_ground_wave.c)
extern MATRIX g_MagicPlace; // of the summon
extern SVECTOR g_MagicPlaceAngle;
extern MATRIX g_MagicWaveBaseMat;
extern MATRIX g_MagicWaveMat;
extern RECT g_MagicWaveRect;

void MagicRenderStageToRect(MATRIX* mat, RECT* rect);
void MagicDrawGroundWave(void);

#endif
