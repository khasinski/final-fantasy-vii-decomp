#include "chocobo_retail.h"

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
