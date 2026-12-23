//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR targetPos; // of a beam: its yaw is in vy
    s16 scale;
    s16 pad16;
    s16 length;
    s16 index; // of a spark: its phase
    s16 target;
    s16 pad1E;
} MagicSightEffect;

extern MagicSightEffect g_BattleEffectSlots[];
extern MATRIX g_MagicBeamBasis;

// The beams of search, all of the same width; their sparks play two animations.
#define BEAM_WIDTH(index) 0x3000
#define BEAM_YAW_SHIFT 5
#define SPARK_START(spark) ((spark)->index = 0)
#include "search_sight.c"
