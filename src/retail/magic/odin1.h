#ifndef RETAIL_MAGIC_ODIN1_H
#define RETAIL_MAGIC_ODIN1_H

#include "effect.h"

// Gungnir: Odin throws his spear at one target.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation; // or the velocity of a splash, or the way of the spear
    s16 scale;
    s16 width;
    s16 pad18[4];
} MagicOdinEffect;

// The clouds are made of many small sprites with a list of their own.
#define PARTICLE_COUNT 500

typedef struct MagicParticle {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
} MagicParticle;

// How the vertices of a model start
typedef struct {
    s32 size; // of the vertices, in bytes
    SVECTOR vertices[1];
} MagicVertexList;

extern MagicOdinEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern MATRIX g_MagicView; // of the scene
extern MagicVertexList g_MagicShellModel;
extern MagicVertexList g_MagicCoreModel;

SVECTOR* ApplyMatrixSV(MATRIX* matrix, SVECTOR* in, SVECTOR* out);
int RotTransPers3(SVECTOR* v0, SVECTOR* v1, SVECTOR* v2, long* sxy0, long* sxy1, long* sxy2, long* p, long* flag);
void MagicGetVertexDeltas(MagicVertexList* from, SVECTOR* to, SVECTOR* deltas);
void MagicStartZoom(s32 from, s32 to, s32 frames);

#endif
