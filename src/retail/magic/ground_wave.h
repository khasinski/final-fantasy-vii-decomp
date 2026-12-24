#ifndef MAGIC_GROUND_WAVE_H
#define MAGIC_GROUND_WAVE_H

#include "effect.h"
#include "render_target.h"

// The ground under a scene, copied as a texture for the wave that runs over it (kujata_ground_wave.c)
extern MATRIX g_MagicPlace; // of the scene
extern SVECTOR g_MagicPlaceAngle;
extern MATRIX g_MagicWaveBaseMat;
extern MATRIX g_MagicWaveMat;
extern RECT g_MagicWaveRect;

#endif
