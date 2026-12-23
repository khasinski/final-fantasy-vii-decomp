//! PSYQ=3.3 CC1=2.6.3

// The fires over the pot, one for each of its ingredients.
#define FIRE_UPDATE MagicUpdateIngredient
#define FIRE_SPRITE g_MagicIngredientSprite
#define FIRE_MATRIX g_MagicIngredientMat
#define FIRE_PULSES g_MagicIngredientPulses
#define FIRE_SCALE 0x1900
#define FIRE_GLOW_SCALE 0x1CCC
#define FIRE_FORWARD 800
#define FIRE_GLOW_SHIFT 6
#include "hades_fire.c"
