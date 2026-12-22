//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

extern s16 g_SnowSegmentFraction;
extern s16 g_SnowHeading;
extern VECTOR g_SnowSavedPosition;
extern s16 g_SnowSavedSegment;
extern s16 g_SnowSavedFraction;
extern s16 g_SnowSavedHeading;
extern SnowPoint g_SnowSegmentOrigin;

void SnowSavePosition(void) {
    g_SnowSavedPosition = g_SnowRider.position;
    g_SnowSavedSegment = g_SnowSegment;
    g_SnowSavedFraction = g_SnowSegmentFraction;
    g_SnowSavedHeading = g_SnowHeading;
}

void SnowRestorePosition(void) {
    g_SnowRider.position = g_SnowSavedPosition;
    g_SnowSegment = g_SnowSavedSegment;
    g_SnowSegmentFraction = g_SnowSavedFraction;
    g_SnowHeading = g_SnowSavedHeading;
}

void SnowLoadSegmentOrigin(void) {
    SnowPoint* point = &g_SnowCourse->points[g_SnowSegment];

    g_SnowSegmentOrigin.x = point->x;
    g_SnowSegmentOrigin.y = point->y;
    g_SnowSegmentOrigin.z = point->z;
}
