#ifndef RETAIL_MAGIC_LAMU_H
#define RETAIL_MAGIC_LAMU_H

#include "effect.h"

// Ramuh (Lamu): lightning opens the ground, the summon rises from it and discharges his staff
// over the targets.
#define SUMMON_ACTOR 3 // the slot of the summon's own model
#define STAFF_PART 45
#define GROUND_STEP_COUNT 8 // moves and rests in turn

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of an arc and a corona: the rotation
    CVECTOR rotation;
    CVECTOR spin;
    s16 size;
    s16 pad1E;
} MagicLamuEffect;

extern MagicLamuEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern SpriteAnim g_MagicOrbFrames;
extern SVECTOR* g_MagicSource; // where the lightning comes from
extern MATRIX g_MagicScene;
extern MagicLamuEffect* g_MagicShake; // the task that shakes the camera
extern SVECTOR* g_MagicGroundShapes[GROUND_STEP_COUNT / 2];
extern s16 g_MagicGroundTimes[GROUND_STEP_COUNT];

void* MagicAddArc(SpriteRenderDesc* desc, u_long** ot, s32 otLen, void* prim);
void* MagicAddOrb(SpriteRenderDesc* desc, u_long** ot, s32 otLen, void* prim);
void BattleMatrixOrthonormalize(MATRIX* m);

#endif
