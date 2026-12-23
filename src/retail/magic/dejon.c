//! PSYQ=3.3 CC1=2.6.3
#define GROUND_SCALE 0x2500
#define PILLAR_SCALE 0x3000
#define SPARKLE_FRAMES 27
#define SPARKLE_ANGLE(frame) (((frame) << 11) / SPARKLE_FRAMES)
#include "heart2.c"
