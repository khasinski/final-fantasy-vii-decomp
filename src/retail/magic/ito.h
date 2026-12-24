#ifndef MAGIC_ITO_H
#define MAGIC_ITO_H

#include "effect.h"

// Threads are spat at the target and wind around it.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is; of the spit: its rotation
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

#define LINE_COUNT 200
#define LINE_FRAMES 10
#define THREAD_COUNT 20
#define THREAD_FRAMES 40
#define THREAD_FLIGHT 10 // frames until a thread reaches the target and begins to wind

extern MagicThreadEffect g_BattleEffectSlots[];
extern SpriteAnim* g_MagicWebFrames[3]; // the first two are used
extern MagicThreadLine g_MagicLines[LINE_COUNT];
extern s16 g_MagicTurn;
extern SpriteRenderDesc g_MagicSpit;
extern SpriteRenderDesc g_MagicWeb;

void MagicDrawSpit(void);
void MagicDrawWeb(void);
MagicThreadLine* MagicAddLine(void);
void MagicUpdateLines(void);

#endif
