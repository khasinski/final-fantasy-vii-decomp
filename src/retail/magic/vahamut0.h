#ifndef RETAIL_MAGIC_VAHAMUT0_H
#define RETAIL_MAGIC_VAHAMUT0_H

#include "effect.h"

// The slot of every part of the effect. Some parts have a view of their own.
typedef struct {
    s16 startFrame; // EFFECT_DONE ends the part
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 pad14[4];
    s16 scale;
    s16 spin;
} Vahamut0Effect;

// The view of the clouds and of the sequence that starts them: the rotations of the two shells.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR rotA;
    SVECTOR rotB;
    s16 pad14[6];
} Vahamut0Clouds;

// How long the sky, the stars and the clouds of the scene in space are drawn
#define SPACE_FRAMES 550


// Scratchpad of the effects that place a model themselves.
typedef struct {
    VECTOR scale;
    MATRIX mat;
} Vahamut0ModelWork;

typedef struct {
    VECTOR scale;
    MATRIX mat;
    DVECTOR screen;
    s32 depth;
    s32 depthCue;
    s32 flag;
    s32 centerX;
    s32 centerY;
} Vahamut0SparkWork;

typedef struct {
    SVECTOR point;
    VECTOR scale;
    MATRIX local;
    MATRIX mat;
    s32 flag;
} Vahamut0ShaftWork;

// The bone of the summoned Bahamut that the beam comes out of.
#define VAHAMUT0_MOUTH_BONE 6
#define VAHAMUT0_MOUTH_MATRIX (g_BattleModels[EFFECT_MODEL_SLOT].boneTransforms[VAHAMUT0_MOUTH_BONE].m)

// A quad of a sprite frame, in units of 32.
typedef struct {
    u32 flags;
    u16 x;
    u16 y;
    u16 u;
    u16 v;
    u16 tpage;
    u16 clut;
    u16 width;  // texels in the high byte
    u16 height; // texels in the high byte
} Vahamut0SpriteQuad;

typedef struct {
    s16 pad;
    s16 quadCount;
    Vahamut0SpriteQuad quads[1];
} Vahamut0SpriteFrame;

typedef union {
    Vahamut0SpriteFrame* frame;
    Vahamut0SpriteQuad* quad;
} Vahamut0SpritePtr;

typedef struct {
    SVECTOR corners[4];
    s32 depthCue;
    s32 flag;
} Vahamut0SpriteWork;

typedef struct {
    s32 unused00[2];
    VECTOR heading; // the view direction on the ground
    MATRIX roll;
} Vahamut0StarWork;

typedef struct {
    s16 x;
    s16 y;
    u8 u;
    u8 pad05;
    u8 v;
    u8 pad07;
    s32 wh;
    u32 rgbCode;
    u16 tpage;
    u16 clut;
} MagicTileDesc;

typedef struct {
    s16 anim;     // from 1
    s16 distance; // along the axis of the flare
} Vahamut0LensFlare;

typedef struct {
    SVECTOR angles;
    VECTOR scale;
    MATRIX mat;
} Vahamut0GleamWork;

typedef struct {
    s32 unused00[10];
    s32 flag;
} Vahamut0ColumnWork;

typedef struct {
    SVECTOR angles;
    MATRIX mat;
} Vahamut0TurnWork;

// The pool of the rays and the smoke of the blast. Its records are laid out like the slots of the effect.
#define PARTICLE_COUNT 500

typedef Vahamut0Effect MagicParticle;
typedef void (*MagicParticleTask)(void*);

// The effect loads its parts one after another into the same buffers. A file is a list of
// offsets in words, then the parts.
extern u_long g_MagicFile[];
extern u_long g_MagicFaceFile[];
#define FILE_PART(file, index) (&(file)[(file)[index]])

extern Vahamut0Effect g_BattleEffectSlots[];
extern MagicParticle* g_MagicParticles;
extern MagicParticleTask g_MagicParticleTasks[PARTICLE_COUNT];
extern SVECTOR* g_MagicMorphWork; // the four blended vertices of a face
extern Vahamut0SpriteWork* g_MagicSpriteWork;
extern MATRIX g_MagicView;
extern ModelRenderDesc g_MagicCloudAModel;
extern ModelRenderDesc g_MagicCloudBModel;
extern VECTOR g_MagicCloudAScale;
extern VECTOR g_MagicCloudBScale;
extern Vahamut0ModelWork* g_MagicCloudWork;
extern MagicTileDesc g_MagicStarTile;
extern MagicTileDesc g_MagicNebulaTiles[3];
extern DVECTOR g_MagicNebulaPos[3];
extern Vahamut0StarWork* g_MagicStarWork;
extern s32 g_MagicHeadingLength; // squared
extern MATRIX g_MagicSkyMat;
extern MATRIX* g_MagicSkyWork;
extern VECTOR g_MagicSkyScale;
extern ModelRenderDesc g_MagicSkyModel;
extern SVECTOR g_MagicPlanetAPos;
extern ModelRenderDesc g_MagicPlanetAModel;
extern SVECTOR g_MagicPlanetBPos;
extern ModelRenderDesc g_MagicPlanetBModel;
extern s32 g_MagicPlanetStage;
extern Vahamut0LensFlare g_MagicLensFlares[5];
extern SpriteRenderDesc g_MagicLensFlareSprite;
extern CVECTOR g_MagicLensFlareColor;
extern SpriteAnim* g_MagicLensFlareAnims[4];
extern SVECTOR g_MagicLensFlarePos;
extern MATRIX* g_MagicLensFlareWork;
extern ModelRenderDesc g_MagicBeamModel;
extern Vahamut0ModelWork* g_MagicBeamWork;
extern SVECTOR g_MagicFlarePos;
extern ModelRenderDesc g_MagicFlareModel;
extern ModelRenderDesc g_MagicRingModel;
extern MATRIX g_MagicRingMat;
extern MATRIX* g_MagicRingWork;
extern s32 g_MagicRingRest;
extern SVECTOR g_MagicTriVerts[3];
extern ModelRenderDesc g_MagicGlowModel;
extern MATRIX g_MagicGlowMat;
extern SVECTOR g_MagicGlowPos;
extern Vahamut0SparkWork* g_MagicSparkWork;
extern s32 g_MagicSparkAngle;
extern ModelRenderDesc g_MagicBallModel;
extern ModelRenderDesc g_MagicShaftModel;
extern ModelRenderDesc g_MagicTipModel;
extern MATRIX g_MagicShaftEndMat;
extern SVECTOR g_MagicShaftRot;
extern SVECTOR g_MagicMouthRot;
extern Vahamut0ShaftWork* g_MagicShaftWork;
extern ModelRenderDesc g_MagicShockModel;
extern SVECTOR g_MagicShockRot;
extern Vahamut0ModelWork* g_MagicShockWork;
extern ModelRenderDesc g_MagicShockGlowModel;
extern SVECTOR g_MagicShockGlowRot;
extern Vahamut0ModelWork* g_MagicShockGlowWork;
extern TILE g_MagicBgTiles[2];
extern s32 g_MagicBgFlip;
extern ModelRenderDesc g_MagicFaceModelA;
extern ModelRenderDesc g_MagicFaceModelB;
extern SVECTOR g_MagicFaceRotA;
extern SVECTOR g_MagicFaceRotB;
extern MATRIX g_MagicFaceMatA;
extern MATRIX g_MagicFaceMatB;
extern VECTOR* g_MagicFaceScale;
extern u8* g_MagicFaceDeltasA;
extern u8* g_MagicFaceDeltasB;
extern ModelRenderDesc g_MagicGleamModel;
extern Vahamut0GleamWork* g_MagicGleamWork;
extern ModelRenderDesc g_MagicHitFlashModel;
extern SVECTOR g_MagicHitFlashPos;
extern ModelRenderDesc g_MagicDomeModel;
extern Vahamut0ModelWork* g_MagicDomeWork;
extern ModelRenderDesc g_MagicWaveRingModel;
extern Vahamut0ModelWork* g_MagicWaveRingWork;
extern ModelRenderDesc g_MagicRayModel;
extern MATRIX g_MagicRayMat;
extern MATRIX* g_MagicRayWork;
extern SpriteRenderDesc g_MagicSmokeSprite;
extern SpriteAnim g_MagicSmokeAnim;
extern ModelRenderDesc g_MagicColumnModel;
extern ModelRenderDesc g_MagicColumnCoreModel;
extern MATRIX g_MagicColumnMat;
extern MATRIX g_MagicColumnCoreMat;
extern Vahamut0ColumnWork* g_MagicColumnWork;

void* MagicAddMorphedPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer, u8* deltas, s32 weight);
MATRIX* MagicSetSpriteMatrix(SVECTOR* pos, s32 scale, s32 zOffset);
void* MagicAddSpriteTile(MagicTileDesc* desc, u_long* ot, SPRT* prim);
POLY_G3* MagicProjectTriG3(void);
s32 MagicEaseCamera(s32 t, s32 weight);
MagicParticle* MagicAddParticle(MagicParticleTask task);
void* MagicAddProjectedSprite(SpriteRenderDesc* desc, u_long* ot, s32 shift, POLY_FT4* prim);
void MagicDrawPlanetA(void);
void MagicDrawPlanetB(void);
void MagicDrawPlanetC(void);
void MagicUpdateBeam(void);
void MagicUpdateRing(void);
void MagicUpdateSpark(void);

// Parts that the sequence starts
void MagicClearParticles(void);
void MagicUpdateParticles(void);
void MagicDrawClouds(void);
void MagicDrawSkyModel(void);
void MagicDrawStars(void);
void MagicSpawnPlanets(void);
void MagicSpawnBeams(void);
void MagicDrawFlareCore(void);
void MagicSpawnRings(void);
void MagicDrawMouthGlow(void);
void MagicSpawnSparks(void);
void MagicDrawBeamShaft(void);
void MagicDrawShock(void);
void MagicDrawShockGlow(void);
void MagicDrawFace(void);
void MagicDrawBgFlash(void);
void MagicDrawGleam(void);
void MagicDrawGlobe(void);
void MagicDrawColumn(void);
void MagicSpawnSmoke(void);
void MagicDrawHitFlash(void);
void MagicDrawDome(void);
void MagicDrawWave(void);
void MagicSpawnWaveRings(void);
void MagicSpawnRays(void);

#endif
