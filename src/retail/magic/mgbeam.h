#ifndef MAGIC_MGBEAM_H
#define MAGIC_MGBEAM_H

#include "effect.h"

// A beam of rings from the caster to the target.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the path: the target's place
    s16 size;
    s16 depth; // moves a puff towards the camera
    s16 pad18[2];
    s16 target;
    s16 pad1E;
} MagicBeamEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define FLIGHT_FRAMES 8

extern MagicBeamEffect g_BattleEffectSlots[];
extern MATRIX g_MagicHeading; // from the caster to the target

void MulMatrix0(MATRIX* m0, MATRIX* m1, MATRIX* m2);
void MagicDrawMuzzle(void);
void MagicDrawPuff(void);
void MagicUpdatePath(void);
void MagicAttachTarget(s32 target, s32 caster);

#endif
