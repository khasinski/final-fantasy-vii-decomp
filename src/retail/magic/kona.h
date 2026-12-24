#ifndef MAGIC_KONA_H
#define MAGIC_KONA_H

#include "effect.h"
#include "launch.h"

// A thread of orbs flies from the caster to the target, where a ring of powder opens.
#define ORB_COUNT 150

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 angle;
    s16 radius;
    s16 speed;
    s16 kind; // of a sparkle: its picture. Only kind 0 is started, never the splash
    s16 target;
    s16 caster;
} MagicPowderEffect;

// Slots of their own, laid out like those of the effects.
typedef struct {
    s16 state; // 1 while in use, EFFECT_DONE at its end
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 radius;
    s16 scale;
    s16 picture;
    s16 pad1C[2];
} MagicOrb;

extern MagicPowderEffect g_BattleEffectSlots[];
extern MagicOrb g_MagicOrbs[ORB_COUNT];
extern s16 g_MagicOrbIndex;
extern s16 g_MagicFlashDone;

void MagicDrawFlash(void);
void MagicDrawSparkle(void);
void MagicDrawRing(void);
void MagicDrawOrb(void);
void MagicUpdateThread(void);
void MagicUpdatePath(void);
s16 MagicAddOrb(void);

#endif
