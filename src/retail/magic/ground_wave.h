#ifndef MAGIC_GROUND_WAVE_H
#define MAGIC_GROUND_WAVE_H

#include "effect.h"
#include "render_target.h"

// The ground under a scene, which kujata_ground_wave.c copies as a texture: for the wave of kujata, the pits of alex
// and antlion, the portal of knights, and for tupon and vahamut2
extern MATRIX g_MagicPlace; // of the scene
extern SVECTOR g_MagicPlaceAngle;
extern MATRIX g_MagicWaveBaseMat;
extern MATRIX g_MagicWaveMat;
extern RECT g_MagicWaveRect;

#endif
