#include "chocobo_retail.h"

// The models are followed in RAM by their packets. The two courses have different model files.
u8* g_ChocoboLightParams = (u8*)0x1F800000; // The scratchpad
FieldModelData* g_ChocoboModelData = (FieldModelData*)CHOCOBO_MODEL_ADDRESS;
// Signed amounts that are added to the colours of a model: positive tints it, negative darkens it.
ChocoboLight g_ChocoboMountLight[NUM_CHOCOBO] = {
    {0, 80, 0}, {0, 0, 80}, {80, 20, 40}, {80, -40, -40}, {40, -40, 80}, {80, 80, 80},
};
ChocoboLight g_ChocoboPlayerLight[5] = {
    {80, 80, 0}, {0, 80, 0}, {0, 80, 80}, {-80, -80, -80}, {99, 47, -117},
};
ChocoboLight g_ChocoboPlayerLightAlt[5] = {
    {80, 80, 0}, {0, 80, 0}, {0, 80, 80}, {-80, -80, -80}, {51, 9, -27},
};

// Upright textured rectangle without a primitive code; ChocoboInit sets the code, the palette and the page.
#define GAUGE(left, top, right, bottom, u, v, uRight, vBottom)                                                         \
    {0, 0x80, 0x80, 0x80, 0, left, top, u, v, 0, right, top, uRight, v, 0,                                             \
     left, bottom, u, vBottom, 0, right, bottom, uRight, vBottom, 0}

// The map of the course.
POLY_FT4 g_ChocoboCourseMapTemplate = GAUGE(252, 24, 316, 56, 0, 0, 64, 32);
// The frame of the stamina gauge.
POLY_FT4 g_ChocoboGaugeFrameTemplate = GAUGE(20, 120, 36, 216, 236, 159, 251, 255);

// The classes C to S.
ChocoboClassSpeed g_ChocoboClassSpeeds[4] = {
    {2500, 500, 1700, 200},
    {3000, 600, 2200, 300},
    {3500, 700, 3000, 500},
    {5000, 800, 4000, 500},
};

// An arc and a pair of numbers that no code uses.
s32 g_ChocoboUnusedArc[15] = {27, 48, 59, 63, 64, 64, 62, 59, 53, 50, 45, 40, 33, 20, 0};
s16 g_ChocoboUnusedPair[2] = {0, 10};
