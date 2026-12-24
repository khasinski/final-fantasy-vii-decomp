//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

extern s16 g_SnowSavedSegment;
extern s16 g_SnowSavedSection;
extern s16 g_SnowSavedPoly;

void SnowSavePosition(void) {
    g_SnowSavedPosition = g_SnowRider.position;
    g_SnowSavedSegment = g_SnowSegment;
    g_SnowSavedSection = g_SnowCurSec;
    g_SnowSavedPoly = g_SnowPolyIdx;
}

void SnowRestorePosition(void) {
    g_SnowRider.position = g_SnowSavedPosition;
    g_SnowSegment = g_SnowSavedSegment;
    g_SnowCurSec = g_SnowSavedSection;
    g_SnowPolyIdx = g_SnowSavedPoly;
}

void SnowLoadSegmentOrigin(void) {
    SnowPoint* point = &g_SnowCourse->points[g_SnowSegment];

    g_SnowViewOrigin.x = point->x;
    g_SnowViewOrigin.y = point->y;
    g_SnowViewOrigin.z = point->z;
}
