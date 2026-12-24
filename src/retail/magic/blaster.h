#ifndef RETAIL_MAGIC_BLASTER_H
#define RETAIL_MAGIC_BLASTER_H

#include "effect.h"
#include "hit_draw.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 angle;
    s16 kind;
    s16 scale; // of the head of the beam: how far the target is
    s16 speed; // only cleared
    s16 target;
    s16 pad1E;
} MagicBlastEffect;

// Of the beam and its head
#define BEAM_FLIGHT_FRAMES 6 // to the target
#define BEAM_FADE_FRAME 7
#define BEAM_FRAMES 10

extern MagicBlastEffect g_BattleEffectSlots[];
extern MATRIX g_MagicBurstBasis; // the third axis points at the target

void MagicDrawPuff(void);
void MagicDrawShell(void);
void MagicDrawCore(void);
void MagicDrawHit(void);
void MagicDrawSmoke(void);
void MagicDrawBeam(void);
void MagicDrawBeamHead(void);
void MagicDrawBlast(void);

#endif
