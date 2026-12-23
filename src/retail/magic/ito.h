#ifndef MAGIC_ITO_H
#define MAGIC_ITO_H

#include "effect.h"

// Threads are spat at the target and wind around it.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the spit: where the target is
    s16 angle;
    s16 kind; // of a thread: how fast it turns
    s16 radius;
    s16 swing;
    s16 target;
    s16 pad1E;
} MagicThreadEffect;

typedef struct {
    s16 used;
    s16 frame;
    SVECTOR from;
    SVECTOR to;
} MagicThreadLine;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define LINE_COUNT 200
#define LINE_FRAMES 10
#define THREAD_COUNT 20
#define THREAD_FRAMES 40

extern MagicThreadEffect g_BattleEffectSlots[];

void MagicDrawLines(u32 level);
void MagicDrawSpit(void);
void MagicDrawWeb(void);
MagicThreadLine* MagicAddLine(void);
void MagicUpdateLines(void);

#endif
