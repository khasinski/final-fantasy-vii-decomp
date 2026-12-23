#ifndef MAGIC_SATAN_GRID_H
#define MAGIC_SATAN_GRID_H

#include "satan_ground.h"

// The faces of the ground, sorted into the squares of a grid by where their middle is,
// so that the height of the ground under a point is found without looking at them all.
#define GRID_ROWS 14
#define GRID_COLUMNS 9
#define GRID_SQUARE 512
#define GRID_LEFT 2184
#define GRID_BACK 3696
#define GRID_FACES 1042
#define GRID_END ((GridFace*)1)

typedef struct GridFace {
    struct GridFace* next;
    ModelFaceFT4* face; // or a ModelFaceFT3
    s32 isQuad;
} GridFace;

extern GridFace* g_MagicGrid[GRID_ROWS][GRID_COLUMNS];
extern s32 g_MagicGridCount;
extern GridFace g_MagicGridFaces[GRID_FACES];

// Masks of the battle. satan counts in them the faces it tests, and the ones it finds under the point.
extern u16 g_BattleSennkokuTargetMask;
extern u16 g_BattleSennkokuCandidateMask;

#endif
