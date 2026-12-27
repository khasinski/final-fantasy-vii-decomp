#ifndef RETAIL_MAGIC_ODIN1_H
#define RETAIL_MAGIC_ODIN1_H

#include "vertex_morph.h"

// Gunge Lance: Odin throws his spear at one target.
typedef struct {
    s16 startFrame; // of the lightning: the next flash; of a beam and a ray: the frame of the act
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation; // or the velocity of a splash, or the way of the spear
    s16 scale;
    s16 width; // of a ray
    s16 pad18[4];
} MagicOdinEffect;

// From Odin, who stands in the origin of the stage, to the target
#define ODIN_DISTANCE 3400

// The smoke is made of many small sprites with a list of their own.
#define PARTICLE_COUNT 500

// ... or a drop of the rain
typedef struct MagicParticle {
    s16 startFrame; // of the swirl: the frame of MagicUpdateSwirl in which it was made
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
} MagicParticle;

extern MagicOdinEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView; // of the scene
extern s32 g_MagicUpperCloudsModel[];
extern s32 g_MagicLowerCloudsModel[];
extern SVECTOR g_MagicUpperCloudsShape[];
extern SVECTOR g_MagicUpperCloudsDeltas[];
extern SVECTOR g_MagicLowerCloudsShape[];
extern SVECTOR g_MagicLowerCloudsDeltas[];
extern s32 g_MagicMorphLevel;
extern MATRIX g_MagicStageMatrix;
extern SVECTOR g_MagicStageRotation;
extern s32 g_MagicBeamTilt;
extern SpriteAnim g_MagicSplashFrames;
extern SpriteAnim g_MagicSmokeFrames;

void MagicStartZoom(s32 from, s32 to, s32 frames);
void MagicDrawPortal(void);
void MagicUpdateRain(void);
void MagicDrawLightning(void);
void MagicUpdateSwirl(void);
void MagicUpdateRider(void);
void MagicDrawSpear(void);
void MagicUpdateMist(void);
void MagicSpawnDust(void);
void MagicUpdateMorph(void);
void MagicDrawBeam(void);
void MagicUpdateFade(void);
void MagicDrawRay(void);
void MagicDrawRing(void);
void MagicDrawShockwave(void);
void MagicDrawGlare(void);
void MagicDrawSplash(void);
void* MagicAddPortalPrims(ModelRenderDesc* desc, u_long* ot, s32 shift, void* buffer);
void MagicClearParticles(void);
MagicParticle* MagicAddParticle(void (*task)(MagicParticle* particle));
void MagicUpdateParticles(void);

// Models, sprites and animation frames
extern SpriteRenderDesc g_MagicSwirl;
extern SpriteRenderDesc g_MagicMist;
extern SpriteRenderDesc g_MagicDust;

// Positions and transforms
extern MATRIX g_MagicSwirlMatrix;
extern MATRIX g_MagicMistMatrix;
extern MATRIX g_MagicDustMatrix;

// Drawing buffers and scratchpad pointers
extern VectorWork* g_MagicSwirlWork;

// Scene state and timing
extern s32 g_MagicJetAngle;

#endif
