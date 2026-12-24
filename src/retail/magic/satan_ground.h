#ifndef MAGIC_SATAN_GROUND_H
#define MAGIC_SATAN_GROUND_H

#include "effect.h"
#include "model_prims.h"

// The piece of ground that rises under the targets as a face and breaks up.
#define SHARD_FADE_START 4
#define SHARD_LIFE 12

// One face of the ground, thrown up on its own.
typedef struct {
    SVECTOR pos;      // pad: when it goes, the lower the later
    SVECTOR rotation; // pad: how long it has been flying
    s16 spinX;
    s16 height;
    s16 spinZ;
    s16 speed;
} MagicShard;

#define GROUND_BOTH_SIDES 1
#define GROUND_FADE_TO_GREY 2 // else to the far colour

// The renderer's variables, in the scratchpad.
typedef struct {
    s32* model;
    u_long* ot;
    s32 otLen;
    void* prim;
    s32 flags;
    u32 tpage; // in the upper half
    s32 opz;
    s32 pad1C;
    s32 otz;
    s32 flag;
    s32 grey;
    s32 faces; // looked at so far
    MATRIX view;
    MATRIX matrix; // of the shard
    SVECTOR vertices[4];
    SVECTOR middle;
    SVECTOR point; // that the ground is looked for under
    SVECTOR corner; // of the face that was found
    VECTOR normal;
    VECTOR edges[2];
    s32 found;
    s32 squares;
} GroundWork;

extern MagicShard g_MagicShards[];
extern MATRIX g_MagicGroundMatrix; // at the centre of the targets, turned with the caster

void* MagicAddGround(GroundWork* work, s32 depth);
void MagicBreakGround(GroundWork* work);
void* MagicAddShards(GroundWork* work, s32 frame);
void MagicSortGround(GroundWork* work);
void MagicFindGround(GroundWork* work, SVECTOR* pos);

#endif
