#ifndef RETAIL_MAGIC_IFLEET_H
#define RETAIL_MAGIC_IFLEET_H

#include "effect.h"

#define FLAME_FRAMES 9

// Every task except the shock waves and flames below: the parts of the scene, a spark, a puff of fire, a ring.
typedef struct {
    s16 startFrame;
    s16 frame; // of a spark: how many are left
    SVECTOR pos;
    SVECTOR velocity; // of a ring: its rotation
    s16 scale;
    s16 pad16[5];
} IfleetEffect;

// A shock wave or a flame of the ground.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 width;  // of a shock wave: X/Y radius scale
    s16 height; // of a shock wave: Z depth scale
    s16 pad10[8];
} IfleetScaledEffect;

extern IfleetEffect g_BattleEffectSlots[];
extern MATRIX g_MagicPlace;
extern MATRIX g_MagicView;
extern ModelRenderDesc g_MagicPillarModel;
extern MATRIX g_MagicPillarMat;
extern ModelRenderDesc g_MagicShockModel;
extern MATRIX g_MagicShockMat;
extern MATRIX g_MagicFlameMat;
extern SpriteRenderDesc g_MagicFlameDesc;
extern SpriteAnim* g_MagicFlameAnims[FLAME_FRAMES];
extern ModelRenderDesc g_MagicRingModel;
extern MatrixScaleWork* g_MagicRingWork;
extern u_long g_MagicHeatTexture[1];

#endif
