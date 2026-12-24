#ifndef RETAIL_MAGIC_ODIN2_H
#define RETAIL_MAGIC_ODIN2_H

#include "effect.h"

// Steel-Bladed Sword: Odin rides over the targets and cuts one after the other in two.
typedef struct {
    s16 startFrame; // of the cuts and of a pair of halves: the target
    s16 frame;
    SVECTOR pos; // of the halves: on the screen
    s16 pad0C;
    s16 speed; // of the ride, up or down
    s16 pad10[2];
    MATRIX* matrix; // of a ghost of the sword
    SVECTOR* edge;  // of a piece of the sword's trail
    s16 scale;
    s16 pad1E;
} MagicOdinEffect;

typedef struct {
    u8 pad0[0xC];
    s16 flags;
    u8 padE[0x20];
    s16 textureOffset; // set by the texture scripts
    u8 pad30[0x44];
} MagicActorState;

#define ACTOR_HOLD 0x2 // the unit gets no new animation frames while this is set

// Phases of the attack, in frames. The cuts, whose number changes, come before the last one.
#define SKY_LENGTH 84 // the clouds and the moon
#define LOAD_LENGTH 60
#define WAIT_LENGTH 25
#define DESCENT_LENGTH 35
#define RUN_LENGTH 25
#define STROKE_LENGTH 15 // twice
#define LEAVE_LENGTH 15

#define ODIN_SWORD_BONE 18
#define PICTURE_PIXELS 0x800

extern MagicOdinEffect g_BattleEffectSlots[];
extern MagicActorState g_BattleActorStates[];
extern void* g_BattlePrim;
extern MATRIX g_MagicView; // of the scene
extern SVECTOR g_MagicStageRotation;
extern MATRIX g_MagicStageMatrix;
extern s32 g_MagicTargets;
extern s16 g_MagicCutLength; // frames for all cuts
extern u8 g_MagicTargetFlags[]; // BattleModel.specialFlags of those cut
extern u16 g_MagicPicture[PICTURE_PIXELS]; // the palettes of the stage
extern POLY_FT4 g_MagicHalves[2][2]; // by frame

SVECTOR* ApplyMatrixSV(MATRIX* matrix, SVECTOR* in, SVECTOR* out);

#endif
