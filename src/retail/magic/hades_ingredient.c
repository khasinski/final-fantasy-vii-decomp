//! PSYQ=3.3 CC1=2.6.3

// The four fires around the pot. They swing with it.
#define FIRE_UPDATE MagicUpdatePotFire
#define FIRE_SPRITE g_MagicPotFireSprite
#define FIRE_MATRIX g_MagicPotFireMat
#define FIRE_PULSES g_MagicPotFirePulses
#define FIRE_SCALE 0x1900
#define FIRE_GLOW_SCALE 0x1CCC
#define FIRE_FORWARD 800
#define FIRE_GLOW_SHIFT 6
#include "hades_fire.c"
