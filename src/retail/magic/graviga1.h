#ifndef MAGIC_GRAVIGA1_H
#define MAGIC_GRAVIGA1_H

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

// Demi 2: sparks fly to the target, where a halo, circling sparks and streaks of
// light close in on it.
typedef struct {
    s16 startFrame; // of a halo or a circle: also how far ahead of the others it is
    s16 frame;
    s16 target;
    s16 caster;
    SVECTOR pos;
    SVECTOR velocity; // or the rotation
    s16 depth;        // of a circle: its radius
    s16 size;
    u8 pad[4];
} MagicGravityEffect;

// A streak of light, from the start to the end and back.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR start;
    SVECTOR end;
    SVECTOR startSide; // how wide it is
    SVECTOR endSide;
} MagicStreak;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define STREAK_COUNT 20

extern MagicGravityEffect g_BattleEffectSlots[];
extern void* g_MagicPrimBuffer;
extern MagicStreak g_MagicStreaks[STREAK_COUNT];

s32 BattleEffectRegister(void (*callback)(void));
void BattleAddDrawModePrim(u_long* ot, u16 tpage);
void BattleFixedPointRampUpdateInit(s32 level, s32 frames);
void MagicDrawStreak(MagicStreak* streak);

#endif
