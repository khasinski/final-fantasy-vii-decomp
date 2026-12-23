#ifndef MAGIC_HAKOU_H
#define MAGIC_HAKOU_H

#include "effect.h"

// A wave of force: it flies to the target, tearing up the ground on both sides, and
// breaks there into streaks or puffs.
typedef struct {
    s16 startFrame;
    s16 frame;
    u8 target;
    u8 caster;
    s16 size;
    SVECTOR pos;
    SVECTOR velocity; // or the rotation
    MATRIX* matrix;
    s32 pad1C;
} MagicWaveEffect;

typedef struct {
    s16 picture; // of a puff. A streak sets it to EFFECT_DONE at its end, but nothing reads that
    s16 size;    // of a puff. Of a streak: its frame
    SVECTOR pos;
    SVECTOR velocity;
} MagicPiece;

#define CURRENT_DETACHED (&g_BattleDetachedSlots[g_BattleDetachedCursor])
#define STREAK_COUNT 100
#define STREAK_FRAMES 10
#define PUFF_COUNT 50
#define PUFF_FRAMES 15
#define FLIGHT_FRAMES 8 // to the target
#define HIT_END 20      // the last frame of a flight and its hit
#define FIRST_BONE(actor) g_BattleModels[actor].boneIndices[0]

extern MagicWaveEffect g_BattleEffectSlots[];
extern MagicWaveEffect g_BattleDetachedSlots[];
extern MagicWaveEffect* g_MagicPageTask;
extern MATRIX* g_MagicNextMatrix;
extern SVECTOR g_MagicBounceStart;
extern MagicPiece g_MagicPieces[STREAK_COUNT];
extern s32 g_MagicFirst; // the first wave leaves sparks behind

void MagicDrawWave(void);
void MagicUpdateBursts(void);
void MagicDrawStreaks(void);
void MagicDrawPuffs(void);
void MagicUpdateHit(void);

#endif
