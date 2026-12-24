#ifndef MAGIC_ERUPTION_H
#define MAGIC_ERUPTION_H

#include "effect.h"

// Steam, lava or fire shoots out of the ground and falls back. The variants of each part are the small files that set
// macros and include it: _lava red, for one target, _all for all of them.

#define ERUPTION_PARTICLES 300
#define SPURT_FRAMES 60 // new particles come up, and the hit is at the end

typedef struct {
    s16 startFrame;
    s16 frame;
    u8 pad4[20];
    s16 target;
    u8 pad1A[6];
} MagicEruptionEffect;

typedef struct {
    s16 active;
    s16 frame; // starts to count when the particle falls
    s16 scale;
    s16 pad6;
    SVECTOR pos;
    SVECTOR velocity;
} MagicParticle;

extern MagicEruptionEffect g_BattleEffectSlots[];
extern MagicParticle g_MagicParticles[ERUPTION_PARTICLES];
extern SpriteRenderDesc g_MagicParticle;
extern SVECTOR g_MagicPathStart;
extern s16 g_MagicTargets;
extern s16 g_MagicFlashLevel;
extern u_long g_MagicTexture[];

void MagicDrawEruption(void);
void MagicUpdatePath(void);

#endif
