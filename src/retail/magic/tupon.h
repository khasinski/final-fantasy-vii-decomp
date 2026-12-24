#ifndef RETAIL_MAGIC_TUPON_H
#define RETAIL_MAGIC_TUPON_H

#include "effect.h"

// The attack turns the battlefield upside down: whatever comes loose drops away from the ground, towards this height.
#define SKY_HEIGHT -20000
#define SUMMON_DISTANCE 7000 // from the summon to the centre of its targets

// The column of dust and wind where the summon appears: it starts, then all its pieces spread out and fade together.
#define COLUMN_FRAMES 90
#define COLUMN_FADE_FRAMES 10
#define COLUMN_GROW_FRAMES 60

#define PARTICLE_COUNT 300

// Entry of the effect's own list of particles: TuponEffect without the last four bytes.
typedef struct {
    s16 startFrame; // index of a model or a unit, EFFECT_DONE = free
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    u8 rotX; // in 1/256 of a turn
    u8 rotY;
    u8 rotZ;
    u8 pad17;
    s16 scale;
    u16 uvOffset; // place in the ground texture
} MagicParticle;

// The slot of all tasks but the white fade.
typedef struct {
    s16 startFrame; // index of a model or a unit; for the dust and the rings the frame of the spawner, so that they
                    // all end together
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // for a rock its whole way, for a ring its rotation, for the flares the place of the second one
    u8 rotX;
    u8 rotY;
    u8 rotZ;
    u8 pad17;
    s16 scale;
    u16 uvOffset;
    s16 pad1C[2];
} TuponEffect;

typedef struct {
    s16 startFrame;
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

typedef struct {
    VECTOR scale;
    MATRIX mat;
} TuponWhirlWork;

// Applies the sine ease-in `count` times to a 0..0x1000 progress value.
static inline s32 TuponEase(s32 t, s32 count) {
    s32 i;

    for (i = 0; i < count; i++) {
        t = rsin(t / 4);
    }
    return t;
}

// The same curve mirrored: an ease-out.
static inline s32 TuponEaseOut(s32 t, s32 count) {
    s32 i;

    t = 0x1000 - t;
    for (i = 0; i < count; i++) {
        t = rsin(t / 4);
    }
    t = 0x1000 - t;
    return t;
}

typedef void (*MagicParticleTask)(void*);

extern MagicParticle g_MagicParticles[PARTICLE_COUNT];
extern MagicParticleTask g_MagicParticleTasks[PARTICLE_COUNT];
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
extern CVECTOR g_MagicFarColors[];
extern ModelRenderDesc g_MagicDustModel;
extern TuponDebrisWork* g_MagicDustWork;
extern ModelRenderDesc g_MagicWhirlModel;
extern TuponWhirlWork* g_MagicWhirlWork;
extern SpriteAnim* g_MagicRockFrames[16];
extern SpriteRenderDesc g_MagicRockSprite;
extern SVECTOR* g_MagicRockPos;
extern SpriteRenderDesc g_MagicSmokeDescA;
extern SpriteRenderDesc g_MagicSmokeDescB;
extern SpriteAnim g_MagicSmokeAnim;

extern MATRIX g_MagicPlace;   // of the summon
extern SVECTOR g_MagicAngles; // way the summon faces
extern u_long g_MagicTextures[]; // later the buffer for the second file and for ordering tables

MagicParticle* MagicAddParticle(MagicParticleTask task);
MATRIX* MagicSetSpriteMatrix(SVECTOR* pos, s32 scale, s32 depthBias);
void MagicClearParticles(void);
void MagicUpdateParticles(void);
void MagicCopyGround(void);
void MagicStartWhiteFade(s32 frames);
void MagicFadeOutWhite(s32 frames);
void MagicCycleFarColor(void);
void MagicSpawnTuponDust(void);
void MagicSpawnTuponWhirl(void);
void MagicDrawTwinFlare(void);
void MagicSpawnTuponRocks(void);
void MagicUpdateTuponTube(void);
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
