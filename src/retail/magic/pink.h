#ifndef RETAIL_MAGIC_PINK_H
#define RETAIL_MAGIC_PINK_H

#include "effect.h"

#define SPARK_COUNT 200
#define DROP_COUNT 150

// Frames of the attack: the beam reaches the targets, rings open under them, then they are hit.
#define RINGS_FRAME 48
#define HIT_FRAME 80
#define ATTACK_FRAMES 110
#define FLASH_FADE_FRAMES 16 // the screen turns pink in this time
#define FLASH_OUT_FRAME 95

#define SPARK_SPAWN_FRAMES 25 // four new sparks in each
#define SPARK_FRAMES 25
#define SPARK_FADE_FRAMES 8
#define BEAM_FRAMES 45
#define BEAM_FADE_FRAMES 8 // at the start; from BEAM_OUT_FRAME on it goes out
#define BEAM_OUT_FRAME 38
#define DROP_FRAMES 30
#define DROP_FADE_FRAMES 8
#define RING_FRAMES 40
#define RING_DROP_FRAMES 20 // a drop leaps out in each

typedef struct {
    s16 active;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicSpark;

// Slots of their own, laid out like those of the effects.
typedef struct {
    s16 state; // 1 while in use, EFFECT_DONE at its end
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14;
    s16 kind;
    s16 pad18[2];
    s16 pad1C[2];
} MagicDrop;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation; // of the attack: where the target is
    s16 angle;
    s16 pad16;
    s16 length;
    s16 growth;
    s16 pad1C[2];
} MagicBeamEffect;

extern MagicBeamEffect g_BattleEffectSlots[];
extern MagicSpark g_MagicSparks[SPARK_COUNT];
extern MagicDrop g_MagicDrops[DROP_COUNT];
extern s16 g_MagicDropIndex;

s16 MagicAddDrop(void);
void MagicDrawDrop(void);
void MagicDrawRing(void);
void MagicUpdateSparks(void);
void MagicDrawBeam(void);

#endif
