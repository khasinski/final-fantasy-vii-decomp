#ifndef MAGIC_COMET_H
#define MAGIC_COMET_H

#include "effect.h"

// Frames from the sky to the ground
#ifndef COMET_FRAMES
#define COMET_FRAMES 15
#endif

extern s32 g_MagicCaster;

void MagicDrawComet(void);
void MagicDrawCrater(void);
void MagicDrawRock(void);
void MagicDrawBurst(void);

#endif
