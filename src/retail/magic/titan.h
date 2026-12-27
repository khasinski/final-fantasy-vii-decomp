#ifndef MAGIC_TITAN_H
#define MAGIC_TITAN_H

#include "effect.h"

#define PLATE_EDGE 5000 // from the summon to the edge on which the plate of ground turns

// The slot of all tasks but the shaking: models, sprites and the sequence.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of a rock; of dust the direction it leans to; MagicBreakGround keeps other things in it
    s16 scale;
    s16 tilt; // of dust
    u8 angles[3];
    u8 pad1B;
    u8 spin[3];
    u8 pad1F;
} MagicTitanEffect;

extern MagicTitanEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView; // the summon in the world: its place and the way it looks
extern VECTOR g_MagicPos;  // the place again: it lies on g_MagicView.t
extern SVECTOR g_MagicPlaceAngle;
extern s32 g_MagicTargets;    // all who go down with the plate
extern s32 g_MagicHitTargets; // those who are hit
extern SVECTOR g_MagicTargetPos[];
extern s32 g_MagicHoleModel[]; // flat, subtracted from the picture: the dark hole under the lifted plate
extern SpriteAnim g_MagicPuffFrames;
extern SpriteAnim g_MagicDustFrames;

void MagicDrawPuff(void);
void MagicLiftTargets(SVECTOR* rotation, s32 frame);
void MagicRenderGround(SVECTOR* pos, RECT* area);
void MagicBreakGround(void);
void MagicTurnGround(void);
void MagicSetShake(s32 height, s32 decay);

// Models, sprites and animation frames
extern SpriteRenderDesc g_MagicDust;
extern ModelRenderDesc g_MagicRock;
extern ModelRenderDesc g_MagicPlate;
extern ModelRenderDesc g_MagicHole;

// Positions and transforms
extern SVECTOR g_MagicDustRotation;
extern SVECTOR g_MagicDustTilt;
extern VECTOR g_MagicDustScale;
extern MATRIX g_MagicBurstMatrix;
extern SVECTOR g_MagicPlateAngles;
extern MATRIX g_MagicHoleMatrix;

#endif
