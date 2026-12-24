#ifndef RETAIL_MAGIC_SIVA_H
#define RETAIL_MAGIC_SIVA_H

#include "effect.h"

// Shiva: snow drifts in while the summon appears, she gathers cold in her hand and lets it go
// over the targets, and the ice around them bursts.
#define ICE_COUNT 4
#define PARTICLE_COUNT 200
#define FORCE_COUNT 5
#define PUFF_COUNT 500
#define SNOWFLAKE_COUNT 60

typedef struct {
    s16 startFrame; // of a block of ice: which one it is
    s16 frame;
    SVECTOR pos;      // of a block of ice: its rotation
    SVECTOR velocity; // of a flash: its rotation, of a block of ice: its spin
    MATRIX* matrix;
    s16 size;
    s16 shard; // the first of a block of ice
    s32 pad1C;
} MagicSivaEffect;

// Something that pushes the particles about.
enum { FORCE_FREE, FORCE_FAN, FORCE_PULL, FORCE_WIND, FORCE_SWIRL, FORCE_END = -1 };

typedef struct {
    s16 kind;
    s16 unused;
    SVECTOR pos;
    SVECTOR strength;
} MagicForce;

typedef struct {
    s16 forces; // the ones that act on it, as a mask
    s16 life;
    SVECTOR pos;
    SVECTOR velocity;
    void (*draw)(SVECTOR* pos, SVECTOR* lastPos, s32 life);
} MagicParticle;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
} MagicPuff;

typedef struct {
    SVECTOR pos;
    SVECTOR velocity;
    SVECTOR rotation;
    SVECTOR spin;
} MagicShard;

// Matrices and what they are made of, kept in the scratchpad.
typedef struct {
    SVECTOR rotation;
    MATRIX matrix;
} RotationWork;

typedef struct {
    VECTOR scale;
    MATRIX matrix;
} ScaleWork;

typedef struct {
    s32 pad[2];
    VECTOR scale;
    MATRIX matrix;
    MATRIX parent;
} IceWork;

typedef struct {
    VECTOR edges[2];
    VECTOR normal;
} FaceWork;

extern MagicSivaEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView; // of the scene, not the battlefield
extern MagicForce* g_MagicForces;
extern SVECTOR g_MagicHandPos;
extern s32* g_MagicIceModels[ICE_COUNT];
extern SVECTOR g_MagicIcePositions[ICE_COUNT];

MATRIX* MagicSetSpriteMatrix(SVECTOR* pos, s32 scale, s32 depthBias);
void MagicApplyForces(MagicParticle* particle);
s32 MagicUpdateParticles(void);
void MagicClearParticles(void);
MagicParticle* MagicSpawnParticle(SVECTOR* pos, SVECTOR* velocity, s32 life);
void MagicClearPuffs(void);
MagicPuff* MagicSpawnPuff(void (*draw)(MagicPuff* puff));
void MagicUpdatePuffs(void);
void MagicSetForces(MagicForce* forces);
void* MagicAddIce(ModelRenderDesc* desc, u_long** ot, s32 otLen, void* prim);
void* MagicAddShards(ModelRenderDesc* desc, u_long** ot, s32 otLen, void* prim, MATRIX* matrix);
void MagicDrawVeil(void);
void MagicUpdateSnow(void);
void MagicUpdateGather(void);
void MagicUpdateRelease(void);
void MagicDrawSnowflake(void);

#endif
