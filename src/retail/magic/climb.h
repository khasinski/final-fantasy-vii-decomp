#ifndef RETAIL_MAGIC_CLIMB_H
#define RETAIL_MAGIC_CLIMB_H

#include "weapon_model.h"

// The two ends of the blade at one moment.
typedef struct {
    SVECTOR hilt;
    SVECTOR tip;
} MagicBladeEdge;

typedef struct {
    s16 startFrame; // of the update of the trail: the number of edges
    s16 frame;
    SVECTOR pos;
    MagicBladeEdge* edges;
    s16 pad10;
    s16 depthBias;
    s16 pad14[6];
} MagicClimbEffect;

// Scratchpad work area
typedef struct {
    MagicBladeEdge last;
    MagicBladeEdge edge;
    SVECTOR extra;
    VECTOR hilt;
    VECTOR tip;
    MATRIX matrix;
    s32 flag;
} MagicTrailWork;

// Scratchpad work area
typedef struct {
    SVECTOR pos;
    MATRIX matrix;
} MagicFlashWork;

extern MagicClimbEffect g_BattleEffectSlots[];
extern s32 g_MagicCaster;
extern s32 g_MagicTargets;
extern MagicTrailWork* g_MagicTrailWork;
extern MagicFlashWork* g_MagicFlashWork;

void MagicExtendLine(SVECTOR* a, SVECTOR* b, s32 distance, SVECTOR* out);
void MagicDrawTrail(void);
void MagicUpdateTrail(void);

#endif
