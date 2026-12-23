#ifndef RETAIL_MAGIC_ALEX_BEAM_H
#define RETAIL_MAGIC_ALEX_BEAM_H

#include "alex.h"

// The second half of the effect: the beams of Alexander, the blast and the sequence itself.
#define ALEX_MODEL 3
#define ALEX_TARGET_Z 5000 // the middle of the targets in the scene

#define CRACK_COUNT 100

extern SVECTOR g_MagicCracks[CRACK_COUNT][3];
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
