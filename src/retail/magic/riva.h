#ifndef RETAIL_MAGIC_RIVA_H
#define RETAIL_MAGIC_RIVA_H

#include "effect.h"

// Leviathan (Riva): a sphere of water bursts and the summon appears, it rises on a wave, and a
// tidal wave rolls over the targets.

// Phases of the summon, in frames. MagicUpdateRiva walks through them.
#define GATHER_LENGTH 60
#define BURST_LENGTH 15
#define APPEAR_LENGTH 20
#define TURN_LENGTH 10
#define ROAR_LENGTH 30
#define PAUSE_LENGTH 15
#define RISE_LENGTH 45
#define TIDAL_LENGTH 27
#define SPRAY_LENGTH 35

#define SPHERE_GROW_FRAMES 45
#define SPHERE_LIFETIME 65
#define SPHERE_FACE_MAX 300
#define DROPLET_LIFETIME 15
#define SPLASH_COUNT 300
#define PULSE_FRONT_FRAMES 135
#define PULSE_LIFETIME 182
#define TIDAL_FADE_FRAME 47
#define TIDAL_LIFETIME 62
#define TIDAL_VERTEX_COUNT 480
#define TIDAL_MORPH_FRAMES 4 // between two shapes

// models refer to their vertices by byte offset
#define VERTEX_INDEX(offset) ((offset) / (s32)sizeof(SVECTOR))

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14[4];
    s16 actor;
    s16 caster;
} MagicRivaEffect;

typedef struct {
    s16 startFrame; // EFFECT_DONE when the entry is free
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
} MagicSplash;

// A model whose faces are drawn apart from each other.
typedef struct {
    ModelRenderDesc base;
    SVECTOR* faceOffsets; // added to the vertices, one per face
} MovedModelRenderDesc;

extern MagicRivaEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView; // of the scene, not the battlefield
extern SVECTOR g_MagicFaceOffsets[SPHERE_FACE_MAX]; // how far each face of the burst has flown
extern SVECTOR g_MagicFaceVelocities[SPHERE_FACE_MAX];
extern s32 g_MagicFaceCount;

MATRIX* MagicSetMatrixPosition(SVECTOR* pos, s32 depthBias, MATRIX* m);
void MagicSetupBurst(void);
void MagicDrawSphere(void);

#endif
