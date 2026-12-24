//! PSYQ=3.3 CC1=2.6.3
#include "sldfang_claw.h"

// The trail follows the hand of the caster, and the claw winds around the trail.
#define CLAW_FUNCTION MagicDrawClaw
#define CLAW_LOOK 0
#define CLAW_SHAPE g_MagicClawShape
#define CLAW_SLOW_FRAMES 10
#define CLAW_FADE_START 16
#define CLAW_FRAMES 24
#include "sldfang_claw_draw.h"
#undef CLAW_FUNCTION
#undef CLAW_LOOK
#undef CLAW_SHAPE
#undef CLAW_SLOW_FRAMES
#undef CLAW_FADE_START
#undef CLAW_FRAMES

// The second set is shorter and lasts less.
#define CLAW_FUNCTION MagicDrawShortClaw
#define CLAW_LOOK 1
#define CLAW_SHAPE g_MagicShortClawShape
#define CLAW_LONGEST SHORT_TRAIL_LENGTH
#define CLAW_SLOW_FRAMES 2
#define CLAW_FADE_START 7
#define CLAW_FRAMES 16
#include "sldfang_claw_draw.h"
