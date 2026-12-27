#ifndef MAGIC_BEAM_H
#define MAGIC_BEAM_H

#include "effect.h"

// The two entries of the overlay fire the same beam in blue and in yellow.
extern s32 g_MagicYellow;

void MagicDrawSpark(void);

// Models, sprites and animation frames
extern SpriteRenderDesc g_MagicBurst;

// Scene state and timing
extern s32 g_MagicBeamBlue[];
extern s32 g_MagicBeamYellow[];
extern s32 g_MagicGlowBlue[];
extern s32 g_MagicGlowYellow[];
extern s32 g_MagicTargets; // never read

// Positions and transforms
extern VECTOR g_MagicUp;
extern SVECTOR g_MagicTargetPos; // pad: the target's radius + 0x100
extern SVECTOR g_MagicCasterPos; // pad: the same of the caster, never read
extern VECTOR g_MagicDirection;  // from the caster to the target; never read

#endif
