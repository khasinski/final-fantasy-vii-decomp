#ifndef RETAIL_MAGIC_TUPON_H
#define RETAIL_MAGIC_TUPON_H

#include "effect.h"

// The attack turns the battlefield upside down: whatever comes loose drops away from the ground, towards this height.
#define SKY_HEIGHT -20000
#define SUMMON_ACTOR EFFECT_MODEL_SLOT
#define SUMMON_DISTANCE 7000 // from the summon to the centre of its targets

// Entry of the effect's own list of 300 particles.
typedef struct {
    s16 state; // index of a model or a unit, EFFECT_DONE = free
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    u8 rotX; // in 1/256 of a turn
    u8 rotY;
    u8 rotZ;
    u8 pad17;
    s16 scale;
    u16 uvOffset; // place in the ground texture
} MagicSubSlot28;

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    u8 rotX;
    u8 rotY;
    u8 rotZ;
    u8 pad17;
    s16 scale;
    u16 uvOffset;
    s16 pad1C[2];
} TuponEffect;

typedef struct {
    s16 state;
    s16 frame;
    s32 level;
    s32 pad08;
    s32 step;
    s32 pad10[4];
} TuponFadeEffect;

typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX mat;
} TuponDebrisWork;

extern MagicSubSlot28 g_MagicSubSlots300[300];
extern void (*g_MagicSubFuncs300[300])(void*);
extern TuponFadeEffect* g_MagicFadeSlot;
extern TILE g_MagicFadeTiles[2];
extern s32 g_MagicFadeFlip;
extern ModelRenderDesc g_MagicFlareModel;
extern SVECTOR g_MagicOriginPos;
extern ModelRenderDesc g_MagicDebrisModel;
extern s32* g_MagicDebrisModels[];
extern TuponDebrisWork* g_MagicDebrisWork;
extern MATRIX g_MagicView;
extern MATRIX g_MagicGlobeMat;
extern MATRIX* g_MagicGlobeWork;
extern ModelRenderDesc g_MagicGlobeModel;
extern SpriteRenderDesc g_MagicSmokeDescA;
extern SpriteRenderDesc g_MagicSmokeDescB;
extern SpriteAnim g_MagicSmokeAnim;
extern void* g_BattlePrim;

extern MATRIX g_MagicLocal;    // place of the summon
extern SVECTOR g_MagicAngles; // way the summon faces
extern u8 g_BattleStageHideFlags;
extern u_long g_MagicTextures[]; // later the buffer for the second file and for ordering tables

MagicSubSlot28* MagicSubAlloc300(void (*fn)(void*));
MATRIX* MagicSetSpriteMatrix(SVECTOR* pos, s32 scale, s32 depthBias);
void MagicUpdateParticles(void);
void MagicDrawGroundWave(void);
void MagicStartWhiteFade(s32 frames);
void MagicFadeOutWhite(s32 frames);
void MagicCycleStageColor(void);
void MagicSpawnWhirl(void);
void MagicSpawnWhirlRings(void);
void MagicDrawTwinFlare(void);
void MagicSpawnTuponRocks(void);
void MagicUpdateTornado(void);
void MagicSpawnDebrisRocks(void);
void MagicDrawSpinGlobe(void);
void MagicFlipWorld(void);
void MagicDrawHoles(void);
void MagicSpawnFallingGround(void);
void MagicDropTarget(s16 target);
void MagicShowSummon(void);
void MagicWhitenSky(void);
void MagicDrawDebrisModel(MATRIX* mat, s32 index, u16 uvOffset);

#endif
