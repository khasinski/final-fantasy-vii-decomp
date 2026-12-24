//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "assets.h"
#include "course_layout.h"

// The shape of the courses: the tiles, and the lists that put them together.

SnowTile g_SnowTiles[] = {
#include SNOW_ASSET(g_SnowTiles)
};

u8 g_SnowSectionTiles[] = {
#include SNOW_ASSET(g_SnowSectionTiles)
};

s32 g_SnowSectionModels[] = {
#include SNOW_ASSET(g_SnowSectionModels)
};

SnowPoint g_SnowSectionOrigins[] = {
#include SNOW_ASSET(g_SnowSectionOrigins)
};

s16 g_SnowSectionHeadings[] = {
#include SNOW_ASSET(g_SnowSectionHeadings)
};

// SNOW_SEGMENT_*. One segment of the first game also has 0x40, which no code reads.
u8 g_SnowSectionFlags[] = {
#include SNOW_ASSET(g_SnowSectionFlags)
};

u8 g_SnowSectionTilesAhead[] = {
#include SNOW_ASSET(g_SnowSectionTilesAhead)
};
