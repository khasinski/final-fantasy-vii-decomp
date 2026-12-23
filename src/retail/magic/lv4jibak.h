#ifndef MAGIC_LV4JIBAK_H
#define MAGIC_LV4JIBAK_H

#include "effect.h"

// An arc of lightning fades in between the caster and each target, then shrinks from the caster's end and discharges at
// the target.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 radius; // of the target; of a spark: its size
    s16 size;
    s16 arc;
    s16 timer; // the frame at which the state ends
    s16 state;
    s16 target;
    s16 pad18[4];
} MagicArcEffect;

typedef struct {
    SVECTOR pos;
    VECTOR axis; // turns the cross-section to face along the arc
    s32 angle;
} ArcNode;

typedef struct {
    s32 pad0;
    s32 count;
    s32 first; // the first node that is still there
    s32 padC[2];
    VECTOR direction;
    VECTOR side;
    s32 pad34[2];
    ArcNode nodes[48];
} MagicArc;

// Shared by all the functions, in the scratchpad.
typedef struct {
    s32 pad0;
    s32 p;
    s32 otz;
    s32 flag;
    SVECTOR points[6];
    long corners[4]; // on the screen
    long lastCorners[4];
    s32 lastOtz; // while an arc is laid out: the length of a segment
    s32 amplitude;
    s32 phase;
    s32 pad6C[3];
    s32 phaseStep;
    s32 pad7C;
    MATRIX local;
    MATRIX screen;
    VECTOR vectors[4];
} ArcWork;

#define ARC_WORK ((ArcWork*)0x1F800000)
#define ARC_WIDTH 26

enum { ARC_FADE_IN, ARC_HOLD, ARC_SHRINK, ARC_SPARK, ARC_WAIT, ARC_HIT, ARC_END };

extern MagicArcEffect g_BattleEffectSlots[];
extern MagicArc g_MagicArcs[];

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);

void MagicUpdateArc(void);
void MagicDrawArc(ArcWork* work, MagicArc* arc, s32 color);
void MagicDrawArcSpikes(ArcWork* work, MagicArc* arc);

#endif
