#ifndef RETAIL_MAGIC_ODIN2_H
#define RETAIL_MAGIC_ODIN2_H

#include "effect.h"

// Steel-Bladed Sword: Odin rides at the targets and strikes three times, then those that were hit fall in two, one
// after another.
typedef struct {
    s16 startFrame; // of the cuts and of a pair of halves: the target; of the sword: its next edge;
                    // of an edge of its trail: the number in it; of a ghost: the frame of the stroke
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

// Phases of the attack, in frames. The cuts, whose number changes, come before the last one. The first two are of the
// ride only: it is a frame ahead of MagicUpdateAttack.
#define SKY_LENGTH 84 // until the horizon appears
#define LOAD_LENGTH 60
#define WAIT_LENGTH 25
#define RISE_LENGTH 35
#define RUN_LENGTH 25
#define STROKE_LENGTH 15 // twice
#define SWING_LENGTH 9   // of a stroke: the sword moves and leaves its trail
#define LEAVE_LENGTH 15
#define CUT_FRAMES 15 // for each target

#define ODIN_SWORD_BONE 18
#define PALETTE_PIXELS 0x800

extern MagicOdinEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView; // of the scene
extern SVECTOR g_MagicStageRotation;
extern MATRIX g_MagicStageMatrix;
extern s32 g_MagicTargets;
extern s16 g_MagicCutLength;                // frames for all cuts
extern u8 g_MagicTargetFlags[];             // BattleModel.specialFlags of those cut
extern u16 g_MagicPalettes[PALETTE_PIXELS]; // the palettes of the stage
extern POLY_FT4 g_MagicHalves[2][2];        // by frame
extern SpriteAnim g_MagicGlintFrames;

#endif
