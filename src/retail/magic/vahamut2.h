#ifndef RETAIL_MAGIC_VAHAMUT2_H
#define RETAIL_MAGIC_VAHAMUT2_H

#include "effect.h"

typedef struct {
    u8 x;
    u8 y;
    u8 z;
    u8 pad;
} Vahamut2Spin; // angles in steps of 16 or 1

// The slot of every part of the effect
typedef struct {
    s16 state; // -1 ends the part; also the shape, or the frame of the parent at the birth
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // the rotation of the light shafts
    Vahamut2Spin spin;
    s16 scale;
    s16 fade;
    s16 pad1C[2];
} Vahamut2Effect;

// Where the faces of the broken ground are projected
typedef struct {
    SVECTOR corners[4];
    SVECTOR middle;
    s32 otz;
    s32 opz;
    s32 flag;
} Vahamut2FaceWork;

// How one face of the broken ground flies away
typedef struct {
    s16 delay;
    s16 state;
    SVECTOR pos;
    SVECTOR velocity;
    SVECTOR rotation;
} Vahamut2GroundPiece;

typedef struct {
    SVECTOR rotation;
    MATRIX matrix;
} Vahamut2GroundWork;

typedef struct {
    SVECTOR rotation;
    VECTOR scale;
    MATRIX matrix;
} Vahamut2ModelWork;

typedef struct {
    VECTOR scale;
    MATRIX matrix;
} Vahamut2ScaleWork;

typedef struct {
    MATRIX matrix;
    VECTOR scale;
    DVECTOR xy[3];
    s32 depth;
    s32 flag;
} Vahamut2SkyWork;

#define GROUND_FACES 434
#define SELF (&g_BattleEffectSlots[g_BattleEffectCursor])
#define NEW_PART(callback) (&g_BattleEffectSlots[BattleEffectRegister(callback)])

// Loads the matrix of a model at a point of the world into the GTE.
#define PLACE_MODEL(work, x, y, z, scaleX, scaleY, scaleZ)                                                             \
    (work)->matrix.t[0] = x;                                                                                           \
    (work)->matrix.t[1] = y;                                                                                           \
    (work)->matrix.t[2] = z;                                                                                           \
    (work)->scale.vx = scaleX;                                                                                         \
    (work)->scale.vy = scaleY;                                                                                         \
    (work)->scale.vz = scaleZ;                                                                                         \
    ScaleMatrix(&(work)->matrix, &(work)->scale);                                                                      \
    CompMatrix(&g_MagicView, &(work)->matrix, &(work)->matrix);                                                        \
    SetRotMatrix(&(work)->matrix);                                                                                     \
    SetTransMatrix(&(work)->matrix)

extern Vahamut2Effect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern MATRIX g_MagicView;

extern s32 g_MagicGroundModel[];

extern Vahamut2ScaleWork* g_MagicDomeWork;
extern MATRIX g_MagicDomeMat;
extern ModelRenderDesc g_MagicDomeModel;
extern MATRIX g_MagicOverlayMat;
extern ModelRenderDesc g_MagicOverlayModel;
extern CVECTOR g_MagicOrbBaseColor;
extern SpriteRenderDesc g_MagicOrbDesc;

MATRIX* MagicSetSpriteMatrix(SVECTOR* pos, s32 scale, s32 depthBias);
s32 MagicEase(s32 t, s32 mode);
void* MagicAddGroundFaces(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, MATRIX* matrix);

#endif
