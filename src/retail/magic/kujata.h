#ifndef RETAIL_MAGIC_KUJATA_H
#define RETAIL_MAGIC_KUJATA_H

#include "effect.h"

typedef struct {
    u8 pad00[0x8];
    s16 frame;
} KujataSpriteDesc;

typedef struct {
    SVECTOR rot;
    MATRIX view;
    MATRIX rotMat;
} KujataRingWork;

typedef struct {
    SVECTOR verts[33][16];
} KujataWaveGrid;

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

// The texture of the ice on a shard: three corners.
typedef struct {
    u16 uv0;
    u16 uv1;
    u16 uv2;
} KujataShardUv;

extern KujataSpriteDesc g_MagicSparkDesc;
extern u8 g_MagicSparkMaxFrame;
extern ModelRenderDesc g_MagicFlashModel;
extern MATRIX g_MagicFlashMat;
extern ModelRenderDesc g_MagicIceBurstModel;
extern MATRIX g_MagicView;
extern MATRIX g_MagicIceRingBase;
extern KujataRingWork* g_MagicRingWork;
extern ModelRenderDesc g_MagicIceRingModel;
extern SVECTOR* g_MagicIceRingPlaces;
extern SpriteRenderDesc g_MagicIceRingSprite;
extern SpriteRenderDesc g_MagicShardGlint;
extern ModelRenderDesc g_MagicBoltFlashModel;
extern MATRIX g_MagicWaveBaseMat;
extern MATRIX g_MagicWaveMat;
extern s16 g_MagicWaveScale;
extern s16 g_MagicWaveFlip;
extern s32 g_MagicWaveZ;
extern RECT g_MagicWaveRect;
extern KujataWaveGrid* g_MagicWaveGrid;
extern ModelRenderDesc g_MagicBodyModel;
extern MATRIX g_MagicBodyMat;
extern MATRIX* g_MagicBodyWork;
extern s32 g_MagicMeteorAngle;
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
extern SpriteAnim* g_MagicSmokeFrames[16];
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
extern SVECTOR g_MagicStartRot;
extern MATRIX g_MagicStartMat;
extern u8* g_MagicTimPtr;
extern u8* g_MagicTimPtr2;
extern s32 g_MagicCamScriptA;
extern s32 g_MagicCamScriptB;
extern u8 g_BattleStageHideFlags;
extern void* g_BattlePrim;

void MagicSetBillboardAt(SVECTOR* pos, s32 scale, s32 zOffset);
s32 MagicEaseZero(s32 t, s32 weight);
void MagicUpdateColorLerp(void);
void MagicUpdateIceShard(void);
void MagicUpdateMeteor(void);
void MagicUpdatePillar(void);
void MagicUpdateFlame(void);
KujataSmoke* MagicSpawnSmoke(SVECTOR* pos);
void MagicDrawBoltFlash(void);
void MagicStartCamScript(s32* script, MATRIX* mat, s32 caster);
void MagicUpdateKujataMain(void);
void* MagicDrawRingModel(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, SVECTOR* to, s16 t, MATRIX* view,
                         MATRIX* local, SpriteRenderDesc* sprite);
void MagicRenderStageToRect(MATRIX* mat, RECT* rect);

#endif
