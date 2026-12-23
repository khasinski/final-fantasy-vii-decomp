#ifndef MAGIC_HAKOU_H
#define MAGIC_HAKOU_H

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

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
    s16 picture; // startFrame of a streak
    s16 size;    // frame of a streak
    SVECTOR pos;
    SVECTOR velocity;
} MagicPiece;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define CURRENT_DETACHED (&g_BattleDetachedSlots[g_BattleDetachedCursor])
#define STREAK_COUNT 100
#define PUFF_COUNT 50
#define FLIGHT_FRAMES 8
#define FIRST_BONE(actor) g_BattleModels[actor].boneIndices[0]

extern MagicWaveEffect g_BattleEffectSlots[];
extern MagicWaveEffect g_BattleDetachedSlots[];
extern s16 g_BattleDetachedCursor;
extern void* g_MagicPrimBuffer;
extern MATRIX* g_MagicNextMatrix;
extern SVECTOR g_MagicBounceStart;
extern MagicPiece g_MagicPieces[STREAK_COUNT];
extern s32 g_MagicFirst; // the first wave leaves sparks behind

s32 BattleEffectRegister(void (*callback)(void));
s32 BattleDetachedRegister(void (*callback)(void));
void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* m);
void MagicDrawWave(void);
void MagicUpdateBursts(void);
void MagicDrawStreaks(void);
void MagicDrawPuffs(void);
void MagicUpdateHit(void);

#endif
