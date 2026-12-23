#ifndef RETAIL_MAGIC_ALEX_BEAM_H
#define RETAIL_MAGIC_ALEX_BEAM_H

#include "alex.h"

// The second half of the effect: the beams of Alexander, the blast and the sequence itself.
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define ALEX_MODEL 3
#define ALEX_TARGET_Z 5000 // the middle of the targets in the scene

typedef struct {
    s16 state; // EFFECT_DONE ends the effect
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    union {
        s32 all;
        u8 axis[4]; // in 1/256 of a turn
    } spin;
    s16 scale;
    s16 rise;
    s16 colorTo; // place in the colours of the beam
    s16 colorFrom;
} AlexEffect;

#define CRACK_COUNT 100

extern SVECTOR g_MagicCracks[CRACK_COUNT][3];
extern AlexEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView;
extern s32 g_MagicTargets;
extern u_long g_MagicTexture[];
extern u8 g_BattleStageHideFlags;
extern MATRIX g_MagicScene; // turned to the targets, behind or before them
extern SVECTOR g_MagicSceneRotation;

void MagicJoltCamera(void);
void MagicUpdateDampedSmoke(void);
s32 MagicSpawnMouthSmoke(void);
void MagicSweepBeam(void);
void MagicDrawBlastBall(void);
void MagicSpawnSpikes(void);
void MagicDrawPillar(void);
void MagicDrawWhiteout(void);
void MagicUpdateRubble(void);
void MagicDrawCracks(void);
void MagicRaiseAlexander(void);
void MagicUpdateAlexander(void);

#endif
