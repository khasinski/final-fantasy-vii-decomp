#ifndef MAGIC_QUEIG_H
#define MAGIC_QUEIG_H

#include "effect.h"
#include "model_prims.h"

#define ROCK_RADIUS 1450

// Break: rings run over the ground, and a rock rises out of it and bursts.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 step; // of an effect: rings started so far
    s16 angle;
    s16 turn;
    s16 radius; // of a puff of dust: where its picture is
    s16 growth; // of a ring: which model it uses; of a puff: its size
    s16 height; // of a puff: how fast it rises; of the rock: how far its shape has changed
    s16 rise;   // of a ring: how much thinner it gets
    s16 pad1A;
    s16 flash; // flashes started so far
    s16 pad1E;
} MagicBreakEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define EFFECT_DESC ((ModelRenderDesc*)0x1F800000)
#define ACTOR_COUNT 10
#define ROCK_VERTICES 97

// One face of the rock, falling on its own.
typedef struct {
    SVECTOR pos;      // pad: when it goes, the higher the later
    SVECTOR rotation; // pad: how long it has been falling
    s16 spinX;
    s16 height;
    s16 spinZ;
    s16 speed;
} MagicShard;

// The renderer's variables, in the scratchpad.
typedef struct {
    s32* model;
    u_long* ot;
    s32 otLen;
    void* prim;
    u32 tpage; // in the upper half
    s32 opz;   // when it is broken up: how many frames that takes
    s32 speed; // of the lowest pieces
    s32 otz;
    s32 pad20;
    s32 faces; // looked at so far
    s32 life;  // of a piece, before it fades
    MATRIX view;
    MATRIX matrix; // of the piece
    u8 pad6C[0x10];
    VECTOR offset;
    VECTOR scale;
    u8 pad9C[0x10];
    SVECTOR pos; // of the rock
    SVECTOR vertices[4];
    SVECTOR middle;
} RockWork;

#define ROCK_WORK ((RockWork*)0x1F800000)

extern MagicBreakEffect g_BattleEffectSlots[];
extern MagicShard g_MagicShards[];
extern s32 g_MagicRockModel[];
extern SVECTOR g_MagicRockStart[ROCK_VERTICES];
extern SVECTOR g_MagicRockEnd[ROCK_VERTICES];
extern SVECTOR g_MagicRockChange[ROCK_VERTICES];
extern s32 g_MagicTargets;

void MagicBreakRock(RockWork* work);
void* MagicAddRock(RockWork* work, s32 frame);
void MagicDrawWave(void);
void MagicDrawDust(void);
void MagicSetRockShape(SVECTOR* shape);
void MagicSetRockChange(SVECTOR* from, SVECTOR* to, SVECTOR* change);
void MagicDrawRockAll(void);
void MagicDrawRock(void);

#endif
