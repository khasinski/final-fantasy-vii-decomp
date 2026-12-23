//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "tile.h"

// The courses are pieces of one long row of segments. A course begins with a segment of that row and says which
// courses it joins.

extern u8 g_SnowSectionTiles[];
extern u8 g_SnowSectionFlags[];
extern u8 g_SnowSectionZones[];
extern s32 g_SnowSectionModels[];
extern s16 g_SnowSectionHeadings[];
extern SnowPoint g_SnowSectionOrigins[];

#define NO_COURSE 0xFF
#define COURSE(first, count, previous, next, nextBranch) \
    {count, 0, previous, next, nextBranch, {0}, &g_SnowSectionTiles[first], &g_SnowSectionFlags[first], \
     &g_SnowSectionZones[first], &g_SnowSectionModels[first], &g_SnowSectionHeadings[first], \
     &g_SnowSectionOrigins[first]}

SnowCourse g_SnowCourses[] = {
#ifdef SNOW_SECOND_COURSE
    COURSE(0, 8, NO_COURSE, 1, 2),
    COURSE(8, 198, 0, 0, 0),
    COURSE(206, 9, 0, 3, 4),
    COURSE(215, 206, 2, 0, 0),
    COURSE(421, 215, 2, 0, 0),
#else
    COURSE(0, 301, NO_COURSE, 1, 2),
    COURSE(301, 50, 0, 3, 4),
    COURSE(451, 50, 0, 5, 6),
    COURSE(351, 50, 1, 0, 0),
    COURSE(401, 50, 1, 0, 0),
    COURSE(501, 50, 2, 0, 0),
    COURSE(551, 50, 2, 0, 0),
#endif
};
