#ifndef RETAIL_MAGIC_BLASTER_H
#define RETAIL_MAGIC_BLASTER_H

#include "effect.h"
#include "hit_draw.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of a spark; of the attack: where the target is
    s16 pad14;
    s16 kind;  // of a puff
    s16 scale; // of the core; of the beam: only its length; of the head of the beam: how far the target is
    s16 speed; // only cleared
    s16 target;
    s16 pad1E;
} MagicBlastEffect;

// Kinds of puffs
#define PUFF_SPARK 0 // rises and spreads
#define PUFF_CLOUD 1
#define PUFF_KINDS 2

// Of the beam and its head
#define BEAM_FLIGHT_FRAMES 6 // to the target
#define BEAM_FADE_FRAME 7
#define BEAM_FRAMES 10

extern MagicBlastEffect g_BattleEffectSlots[];
// From BattleMatrixFromDirection, which writes the axes into the rows: the third one is the direction to the target.
// The effect turns with it as if they were columns, so the beam misses a little if the target is higher or lower.
extern MATRIX g_MagicBurstBasis;

void MagicDrawPuff(void);
void MagicDrawRing(void);
void MagicDrawCore(void);
void MagicDrawHit(void);
void MagicDrawSmoke(void);
void MagicDrawBeam(void);
void MagicDrawBeamHead(void);
void MagicDrawBlast(void);

#endif
