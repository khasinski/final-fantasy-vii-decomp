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
    s16 startFrame; // EFFECT_DONE ends the part; also the shape, or the frame of the parent at the birth
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // the rotation of the light shafts
    Vahamut2Spin spin;
    s16 scale;
    s16 fade;
    s16 pad1C[2];
} Vahamut2Effect;

// The slot of a thin triangle of light
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 pad14[2];
    s16 length;
    s16 turn;
    s16 pad1C[2];
} Vahamut2Ray;

typedef struct {
    VECTOR scale;
    MATRIX matrix;
    DVECTOR xy;
    s32 otz;
    s32 depth;
    s32 flag;
    s32 offsetX;
    s32 offsetY;
} Vahamut2RayWork;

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
    s16 startFrame;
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

// The ground with the fighters rises, climbs out of sight, flies in space and breaks; then everything falls back.
#define RISE_FRAMES 45
#define CLIMB_FRAMES 100
#define SPACE_FRAMES 320
#define BREAK_FRAMES 30
#define FALL_FRAMES 40
#define FLIGHT_FRAMES (RISE_FRAMES + CLIMB_FRAMES + SPACE_FRAMES)

// The fall is not upright: it begins this far to the side.
#define FALL_HEIGHT 20000
#define FALL_WAY 5000
#define NEW_PART(callback) (&g_BattleEffectSlots[BattleEffectRegister(callback)])

// Loads the matrix of a turned model at a point of the world into the GTE.
#define PLACE_MODEL(work, x, y, z, size)                                                                               \
    (work)->matrix.t[0] = x;                                                                                           \
    (work)->matrix.t[1] = y;                                                                                           \
    (work)->matrix.t[2] = z;                                                                                           \
    (work)->scale.vx = (work)->scale.vy = (work)->scale.vz = size;                                                     \
    ScaleMatrix(&(work)->matrix, &(work)->scale);                                                                      \
    CompMatrix(&g_MagicView, &(work)->matrix, &(work)->matrix);                                                        \
    SetRotMatrix(&(work)->matrix);                                                                                     \
    SetTransMatrix(&(work)->matrix)

// Draws the triangle of a ray flat on the screen, from the projected position of the slot.
#define ADD_RAY(work, ray, prim, innerColor, outerColor)                                                               \
    SetRotMatrix(&g_MagicView);                                                                                        \
    SetTransMatrix(&g_MagicView);                                                                                      \
    (work)->otz = RotTransPers(&(ray)->pos, (int*)&(work)->xy, (int*)&(work)->depth, (int*)&(work)->flag);             \
    RotMatrixYXZ(&(ray)->rotation, &(work)->matrix);                                                                   \
    ReadGeomOffset(&(work)->offsetX, &(work)->offsetY);                                                                \
    (work)->matrix.t[0] = (work)->xy.vx - (work)->offsetX;                                                             \
    (work)->matrix.t[1] = (work)->xy.vy - (work)->offsetY;                                                             \
    (work)->matrix.t[2] = ReadGeomScreen();                                                                            \
    (work)->scale.vy = (work)->scale.vz = 0x1000;                                                                      \
    ScaleMatrix(&(work)->matrix, &(work)->scale);                                                                      \
    SetRotMatrix(&(work)->matrix);                                                                                     \
    SetTransMatrix(&(work)->matrix);                                                                                   \
    prim = MagicProjectTriG3();                                                                                        \
    *(u32*)&(prim)->r0 = innerColor;                                                                                   \
    *(u32*)&(prim)->r1 = *(u32*)&(prim)->r2 = outerColor

extern Vahamut2Effect g_BattleEffectSlots[];
extern MATRIX g_MagicView;

extern s32 g_MagicGroundModel[];
extern s32* g_MagicRockModels[3];
extern SVECTOR g_MagicChargePos;
extern MATRIX g_MagicBeamMatrix;
extern MATRIX g_MagicPlace;
extern s32 g_MagicTargets;

extern Vahamut2ScaleWork* g_MagicDiscWork;
extern MATRIX g_MagicDiscMat;
extern ModelRenderDesc g_MagicDiscModel;
extern MATRIX g_MagicOverlayMat;
extern ModelRenderDesc g_MagicOverlayModel;

MATRIX* MagicSetSpriteMatrix(SVECTOR* pos, s32 scale, s32 depthBias);
s32 MagicEaseCamera(s32 progress, s32 strength);
POLY_G3* MagicProjectTriG3(void);
s32 MagicFallOffsetX(s32 height);
void* MagicAddGroundFaces(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, MATRIX* matrix);

// Parts that the sequence starts
void MagicDrawGroundWave(void);
void MagicStartFighter(s32 actor);
void MagicSpawnSmoke(void);
void MagicDrawGround(void);
void MagicSpawnDust(void);
void MagicSpawnRocks(void);
void MagicDrawFlareDisc(void);
void MagicDrawFlareOverlay(void);
void MagicDrawFlares(void);
void MagicSpawnShafts(void);
void MagicDrawPlanet(void);
void MagicDrawSky(void);
void MagicSpawnEnergyOrbs(void);
void MagicDrawChargeBall(void);
void MagicSpawnRays(void);
void MagicDrawBeam(void);
void MagicSpawnDebris(void);
void MagicDrawImpact(void);
void MagicSpawnFallingRocks(void);
void MagicSpawnFallRays(void);

#endif
