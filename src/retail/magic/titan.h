#ifndef MAGIC_TITAN_H
#define MAGIC_TITAN_H

#include "effect.h"

#define FIRST_ENEMY 4
#define PLATE_EDGE 5000 // from the middle of the attack to the edge on which the plate of ground turns

// The slot of all tasks: models, sprites and the sequence.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 roll;
    u8 angles[3];
    u8 pad1B;
    u8 spin[3];
    u8 pad1F;
} MagicTitanEffect;

// The rim of the hole, at the beginning of its model
typedef struct {
    s32 count; // in bytes
    SVECTOR vertices[1];
} MagicPoints;

extern MagicTitanEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView;    // the summon in the world: its place and the way it looks
extern VECTOR g_MagicPos;
extern SVECTOR g_MagicAngles;
extern s32 g_MagicTargets;    // all who go down with the plate
extern s32 g_MagicHitTargets; // those who are hit
extern SVECTOR g_MagicTargetPos[];
extern MagicPoints g_MagicRim;

void MagicDrawSpark(void);
void MagicLiftTargets(SVECTOR* rotation, s32 frame);
void MagicRenderGround(SVECTOR* pos, RECT* area);

#endif
