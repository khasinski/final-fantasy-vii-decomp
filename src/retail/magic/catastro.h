#ifndef MAGIC_CATASTRO_H
#define MAGIC_CATASTRO_H

#include "effect.h"
#include "attack_target.h"

// The slot of all tasks: models, sprites and the sequence.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of a line: its end
    s16 scale;
    s16 pad16[5];
} MagicCatastroEffect;

// The phases of the attack, in frames. The caster and the sequence go through them side by side.
#define PHASE_DRAW 54 // the caster draws the weapon
#define PHASE_JUMP 10
#define PHASE_WAIT 19
#define PHASE_BEAM 115
#define PHASE_LAND 10

extern MagicCatastroEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicBeamStart;
extern SVECTOR g_MagicBeamEnd;
extern SVECTOR g_MagicBeamTarget;
extern SpriteAnim g_MagicSmokeFrames;
extern s32 g_MagicHitTargets;
extern s32 g_MagicMoveTime;  // of the beam for a target, in frames: the sum of the next two
extern s32 g_MagicReachTime; // straight to the target
extern s32 g_MagicBendTime;  // in a bend towards the next one
extern SpriteAnim g_MagicFlashFrames;
extern MATRIX g_MagicBeamView;
extern MATRIX g_MagicScene; // in catastro_wave.c t[2] is the z of the centre of the targets

void MagicAddSparkles(void);
s32 MagicAimBeam(SVECTOR* from, SVECTOR* to, MATRIX* matrix);
s32 MagicMoveBeam(SVECTOR* pos);
void MagicPushWave(SVECTOR* pos);
void MagicDrawGlow(void);
void MagicDrawFlash(void);
void MagicDrawSmoke(void);
void MagicDrawLine(void);
void MagicAddTrail(void);
void MagicUpdateRipple(void);
void MagicUpdateBeam(void);
void MagicDrawFlare(void);
void MagicShakeScreen(void);
void MagicFadeStage(void);
void MagicMoveCaster(void);
void MagicRenderStage(SVECTOR* pos, RECT* rect);

#endif
