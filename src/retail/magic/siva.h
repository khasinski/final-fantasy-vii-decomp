#ifndef RETAIL_MAGIC_SIVA_H
#define RETAIL_MAGIC_SIVA_H

#include "effect.h"
#include "view.h"
#include "work_types.h"

// Shiva: snow drifts in while the summon appears, she gathers cold in her hand and sends shards
// of ice to the targets. Blocks of ice grow there and break up.
#define ICE_COUNT 4
#define PARTICLE_COUNT 200
#define FORCE_COUNT 5 // that MagicAddForce looks through; the lists of the effect are shorter
#define PUFF_COUNT 500
#define ICE_SHARD_COUNT 60 // that fly at once: four a frame, for 15 frames each

typedef struct {
    s16 startFrame; // of a block of ice: which one it is
    s16 frame;
    // Of a block of ice: the rotation of its shards. The glow and the flashes do not read it, they stay at the hand.
    SVECTOR pos;
    // Of a flash: its rotation, of a block of ice: the spin of its shards, of an ice shard: against its way
    SVECTOR velocity;
    MATRIX* matrix;
    s16 size;
    s16 shard; // the first of a block of ice
    s32 pad1C;
} MagicSivaEffect;

// Something that pushes the particles about.
enum { FORCE_FREE, FORCE_FAN, FORCE_PULL, FORCE_WIND, FORCE_SWIRL, FORCE_END = -1 };

typedef struct {
    s16 kind;
    s16 unused; // only cleared
    SVECTOR pos;
    SVECTOR strength; // of a fan also the direction, of a swirl the axis
} MagicForce;

typedef struct {
    s16 forces; // the ones that act on it, as a mask
    s16 life;   // frames left, 0: free
    SVECTOR pos;
    SVECTOR velocity;
    void (*draw)(SVECTOR* pos, SVECTOR* lastPos, s32 life);
} MagicParticle;

// A sparkle that an ice shard leaves behind
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
} MagicPuff;

typedef struct {
    SVECTOR pos;
    SVECTOR velocity;
    SVECTOR rotation; // this and the spin are only set: the shards of a block all turn alike
    SVECTOR spin;
} MagicShard;

// A face of the blocks of ice, with a colour and a page of its own. It addresses vertices by byte offset into the pool.
typedef struct {
    s16 v0, v1, v2;
    u16 tpage;
    u32 color; // with the GPU code
    u32 uv0;   // with the clut
    u16 uv1;
    u16 uv2;
} IceTriangle;

// The faces with four corners follow the triangles.
typedef struct {
    s16 v0, v1, v2, v3;
    u32 color;
    u32 uv0;
    u16 uv1;
    u16 uv2;
    u16 uv3;
    u16 tpage;
} IceQuad;

typedef union {
    s16* list; // the number of faces, before them
    IceTriangle* triangle;
    IceQuad* quad;
} IceFacePtr;

// Of a block of ice: the start is laid out like ModelWork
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

void MagicApplyForces(MagicParticle* particle);
s32 MagicUpdateParticles(void);
void MagicClearParticles(void);
MagicParticle* MagicAddParticle(SVECTOR* pos, SVECTOR* velocity, s32 life);
void MagicClearPuffs(void);
MagicPuff* MagicAddPuff(void (*draw)(MagicPuff* puff));
void MagicUpdatePuffs(void);
void MagicSetForces(MagicForce* forces);
void* MagicAddIce(ModelRenderDesc* desc, u_long** ot, s32 otLen, void* prim);
void* MagicAddShards(ModelRenderDesc* desc, u_long** ot, s32 otLen, void* prim, MATRIX* matrix);
void MagicDrawVeil(void);
void MagicUpdateSnow(void);
void MagicUpdateGather(void);
void MagicUpdateRelease(void);
void MagicDrawIceShard(void);

#endif
