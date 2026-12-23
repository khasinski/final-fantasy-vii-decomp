#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

// A face or a hand of the clock that stands in front of a target.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle; // around the axis of the clock
    s16 heading;
    s16 distance; // in front of the target
    s16 approach;
    s16 scale;
    s16 growth;
    s16 maxScale;
    s16 shrink;
    s16 target;
    s16 pad;
} MagicClockEffect;

#define CLOCK_DESC ((ModelRenderDesc*)0x1F800000) // scratchpad

extern MagicClockEffect g_BattleEffectSlots[];
extern void* g_MagicPrimBuffer;
