#ifndef MAGIC_FLAME_H
#define MAGIC_FLAME_H

#include "effect.h"

// Streams of fire, red, blue or both, from the hands or from two muzzles of the caster.
// flame_start.c aims them.

// One flame of the stream. It flies ahead slower and slower, sinks a little, then rises and dies.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR reach; // how far it flies
    s16 height;
    s16 speed;
    s16 lift; // negative, upwards
    s16 turn; // of the flight, in twenty frames: at a quarter of a circle it is at its farthest
    s16 clut;
    s16 lifetime;
} MagicFlame;

typedef struct {
    s16 startFrame; // or the target of the stream, or its caster
    s16 frame;
    SVECTOR pos;
    SVECTOR direction;
    s16 angle;
    s16 turn;
    s32 pad18[2];
} MagicStreamEffect;

// Scratchpad work of a stream from both hands.
typedef struct {
    SVECTOR direction; // or the angles
    SVECTOR pos;
    MATRIX matrix;
} MagicStreamWork;

// The same for a stream from two muzzles.
typedef struct {
    SVECTOR direction; // or the angles
    SVECTOR pos;
    VECTOR right;
    VECTOR left;
    MATRIX matrix;
    MATRIX unused;
    s32 flag;
} MagicMuzzleWork;

enum { MAGIC_FLAME_RED, MAGIC_FLAME_BLUE, MAGIC_FLAME_MIXED };

#define FLAME_COUNT 200
#define STREAM_FRAMES 18
#define HIT_FRAME 30
#define RIGHT_HAND 8
#define LEFT_HAND 9
#define FLAMES_PER_FRAME 4
#define MUZZLE_BONE 2
#define BLUE_CLUT 0x40

extern MagicStreamEffect g_BattleEffectSlots[];
extern s32 g_MagicTargets;

void MagicStartRight(s32 targets, s32 caster);
void MagicStartLeft(s32 targets, s32 caster);
void MagicStartBoth(s32 targets, s32 caster);
void MagicStartMuzzles(s32 targets, s32 caster);
void MagicAttachRight(s32 target, s32 caster);
void MagicAttachLeft(s32 target, s32 caster);
void MagicUpdateBoth(void);
void MagicUpdateMuzzles(void);

#endif
