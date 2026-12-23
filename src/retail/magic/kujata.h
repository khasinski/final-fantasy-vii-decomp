#ifndef RETAIL_MAGIC_KUJATA_H
#define RETAIL_MAGIC_KUJATA_H

#include "effect.h"

typedef struct {
    SVECTOR rot;
    MATRIX view;
    MATRIX rotMat;
} KujataRingWork;

typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX view;
    MATRIX rotMat;
} KujataCrystalWork;

typedef struct {
    s32 vertexBytes;
    u8 vertices[1]; // then the number of faces and the faces
} KujataModelData;

typedef struct {
    VECTOR edgeA;
    VECTOR edgeB;
    VECTOR normal;
} KujataNormalWork;

typedef struct {
    SVECTOR* corners[4];
    POLY_FT4 prims[2]; // one for each page
} KujataWaveQuad;

#define KUJATA_SCENE_Z -5000 // where the targets are in the scene
#define KUJATA_WAVE_RINGS 32
#define KUJATA_WAVE_SECTORS 16
#define KUJATA_WAVE_RING_WIDTH 384

// The ground as rings around the centre of the targets.
typedef struct {
    SVECTOR verts[KUJATA_WAVE_RINGS + 1][KUJATA_WAVE_SECTORS];
    KujataWaveQuad quads[KUJATA_WAVE_RINGS][KUJATA_WAVE_SECTORS];
} KujataWaveGrid;

typedef struct {
    s32 otz;
    long p;
    long flag;
} KujataWaveWork;

typedef struct {
    SVECTOR center;
    VECTOR offset;
} KujataFloatWork;

typedef struct {
    VECTOR pos;
    long flag;
} KujataBodyStartWork;

typedef struct {
    VECTOR scale;
    MATRIX mat;
} KujataShardWork;

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot; // the flames keep their direction here
    s16 scale;
    s16 speed;
    s16 pad18[4];
} KujataEffect;

// The change of the far colour of the stage keeps this in its slot.
typedef struct {
    s16 state;
    s16 frame;
    CVECTOR startColor;
    CVECTOR endColor;
    s16 t;
    s16 step;
    s16 pad10[8];
} KujataColorLerpEffect;

typedef struct {
    s16 active;
    s16 frame;
    SVECTOR pos;
} KujataSmoke;

typedef struct {
    MATRIX mat;
    long flag;
    SpriteRenderDesc sprite;
} KujataSmokeWork;

typedef struct {
    SVECTOR dir;
    VECTOR toCenter;
} KujataFlameWork;

#define KUJATA_SMOKE_COUNT 160
#define KUJATA_SMOKE_FRAMES 16

// The texture of the ice on a shard: three corners.
typedef struct {
    u16 uv0;
    u16 uv1;
    u16 uv2;
} KujataShardUv;

// The corners of a sprite in the texture.
typedef struct {
    u16 uv0;
    u16 uv1;
    u16 uv2;
    u16 uv3;
} KujataQuadUv;

#define KUJATA_NODES 150  // in the trails of the meteors
#define KUJATA_SHARDS 280 // faces of the crystal

// The trails of the meteors are trees: a node swings around x, z.
typedef struct {
    u8 parent;  // 0: this is a root
    u8 frame;   // of the texture; 0x10: nothing follows this node
    u8 sway;    // of a root: its place in g_MagicMeteorSways
    u8 sparkle; // the node leaves sparks; counts the frames
    s16 radius;
    s16 width;
    s16 angle;
    s16 angle2;
    s16 x;
    s16 y;
    s16 z;
    s16 pad;
} KujataMeteorNode;

// The random swing of a root.
typedef struct {
    s16 angleSpeed;
    s16 angleSpeed2;
    s16 radius;
    s16 radiusSpeed;
    s16 width;
    s16 widthSpeed;
} KujataMeteorSway;

// In the scratchpad.
typedef struct {
    SVECTOR dir;
    SVECTOR rot;
    MATRIX mat;
} KujataTurnWork;

typedef struct {
    SVECTOR v[4];
    KujataTurnWork turn;
    s32 otz;
    s32 p;
    s32 flag;
} KujataQuadWork;

extern KujataEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicSparkDesc;
extern SpriteAnim g_MagicSparkFrames;
extern ModelRenderDesc g_MagicFlashModel;
extern MATRIX g_MagicFlashMat;
extern ModelRenderDesc g_MagicIceBurstModel;
extern MATRIX g_MagicView;
extern MATRIX g_MagicIceRingBase;
extern KujataRingWork* g_MagicRingWork;
extern ModelRenderDesc g_MagicIceRingModel;
extern KujataModelData g_MagicCrystalData;
extern KujataCrystalWork* g_MagicGatherWork;
extern KujataCrystalWork* g_MagicCrystalWork;
extern KujataNormalWork* g_MagicNormalWork;
extern SpriteRenderDesc g_MagicIceRingSprite;
extern SpriteRenderDesc g_MagicShardGlint;
extern ModelRenderDesc g_MagicBoltFlashModel;
extern MATRIX g_MagicWaveBaseMat;
extern MATRIX g_MagicWaveMat;
extern SVECTOR g_MagicPlaceAngle;
extern RECT g_MagicWaveRect;
extern KujataWaveGrid* g_MagicWaveGrid;
extern s32 g_MagicWaveQuadPage;
extern CVECTOR g_MagicWaveColor;
extern KujataWaveWork* g_MagicWaveWork;
extern KujataFloatWork* g_MagicFloatWork;
extern CVECTOR g_MagicStageColors[3];
extern SVECTOR g_MagicBodyStart;
extern KujataBodyStartWork* g_MagicBodyStartWork;
extern ModelRenderDesc g_MagicBodyModel;
extern MATRIX g_MagicBodyMat;
extern MATRIX* g_MagicBodyWork;
extern s32 g_MagicMeteorAngle;
extern KujataMeteorNode g_MagicMeteorNodes[KUJATA_NODES];
extern s32 g_MagicMeteorNodeCount;
extern KujataMeteorSway g_MagicMeteorSways[];
extern s32 g_MagicMeteorSwayCount;
extern KujataQuadUv g_MagicMeteorUv[];
extern KujataQuadWork* g_MagicMeteorQuad;
extern KujataTurnWork* g_MagicMeteorTurn;
extern SVECTOR* g_MagicShardBurst;   // where the pieces fly when the crystal bursts
extern SVECTOR* g_MagicShardPlaces;  // from where they come to the crystal
extern SVECTOR* g_MagicShardOrigins; // where they are in the trails
extern u16* g_MagicShardUvs;         // of the ice, three (KujataShardUv) for each
extern u16 g_MagicShardUvBase[][3];
extern DVECTOR g_MagicShardSpans[4]; // written, never read
extern KujataShardWork* g_MagicIceShardWork;
extern ModelRenderDesc g_MagicIceShardModel;
extern KujataShardWork* g_MagicBoltWork;
extern ModelRenderDesc g_MagicBoltModel;
extern s32 g_MagicBoltSpread;
extern ModelRenderDesc g_MagicWhirlModel;
extern KujataShardWork* g_MagicWhirlWork;
extern ModelRenderDesc g_MagicPillarModel;
extern KujataShardWork* g_MagicPillarWork;
extern s32 g_MagicSmokeNext;
extern KujataSmoke g_MagicSmoke[KUJATA_SMOKE_COUNT];
extern KujataSmokeWork* g_MagicSmokeWork;
extern SpriteAnim* g_MagicSmokeFrames[KUJATA_SMOKE_FRAMES];
extern SpriteRenderDesc g_MagicFlame;
extern KujataFlameWork* g_MagicFlameWork;
extern ModelRenderDesc g_MagicSphereModel;
extern ModelRenderDesc g_MagicSphereCoreModel;
extern MATRIX g_MagicSphereMatA;
extern MATRIX g_MagicSphereMatB;
extern MATRIX g_MagicSphereCoreMat;
extern KujataShardWork* g_MagicSphereWork;
extern u8 g_MagicTimData[];
extern s32 g_MagicTargetMask;
extern MATRIX g_MagicPlace;
extern s16 g_MagicCamScriptA[];
extern s16 g_MagicCamScriptB[];

MATRIX* MagicSetSpriteMatrix(SVECTOR* pos, s32 scale, s32 depthBias);
s32 MagicEaseCamera(s32 progress, s32 strength);
void DpqColor(CVECTOR* in, s32 p, CVECTOR* out);
void MagicUpdateColorLerp(void);
void MagicStartColorLerp(CVECTOR* target, s32 frames);
void MagicSpawnShake(s32 strength, s32 rise, s32 hold, s32 fall);
void MagicUpdateRamp(void);
void MagicDrawBody(void);
void MagicSpawnMeteors(void);
void MagicGatherCrystal(void);
void MagicDrawFlashStar(void);
void MagicSpawnFlashStars(void);
void MagicCalcShardBurst(void);
void MagicDrawCrystal(void);
void MagicSpawnIceShards(void);
void MagicDrawIceBurst(void);
void MagicDrawIceRing(void);
void MagicDrawWhirl(void);
void MagicSpawnPillars(void);
void MagicSpawnBoltFlashes(void);
void MagicResetSmoke(void);
void MagicDrawSmoke(void);
void MagicSpawnFlames(void);
void MagicDrawSphere(void);
void MagicDrawBolt(void);
void MagicSpawnBolts(void);
void MagicDrawGroundWave(void);
void MagicUpdateWave(void);
void MagicStartFloatOnWave(s16 actor);
void MagicUpdateIceShard(void);
void MagicMoveMeteorNodes(void);
void MagicDrawMeteorNodes(void);
void MagicUpdateMeteor(void);
void MagicStartGatheringShards(void);
void MagicUpdatePillar(void);
void MagicUpdateFlame(void);
KujataSmoke* MagicSpawnSmoke(SVECTOR* pos);
void MagicDrawBoltFlash(void);
void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);
void MagicUpdateAttack(void);
void* MagicAddGatheringShards(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, SVECTOR* from, SVECTOR* to,
                              KujataShardUv* uv, s16 t, s16 fade, MATRIX* view, MATRIX* local);
void* MagicAddBurstingShards(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, SVECTOR* velocity,
                             KujataShardUv* uv, s16 t, s16 fade, MATRIX* view, MATRIX* local);
void* MagicAddGlintingShards(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, SVECTOR* velocity, s16 t,
                             s16 fade, MATRIX* view, MATRIX* local);
void* MagicDrawRingModel(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, SVECTOR* to, s16 t, MATRIX* view,
                         MATRIX* local, SpriteRenderDesc* sprite);
void MagicRenderStageToRect(MATRIX* mat, RECT* rect);

#endif
