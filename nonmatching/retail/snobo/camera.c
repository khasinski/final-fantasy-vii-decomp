//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "tile.h"
#include "yaw.h"

#define SNOW_SCRATCH ((void*)0x1F800000)

extern SVECTOR g_SnowLocal;
typedef struct {
    s16 value;
} SnowYaw;

extern SnowYaw g_SnoboTrackYaw;
extern SnowYaw g_SnowSegYaw;
extern MATRIX g_SnowTrackMatrix;
extern MATRIX g_SnowSegmentMatrix;

s32 SnowCalcCourseHeading(SVECTOR* position, SnowTile* tile);
void SnowCalcCameraTarget(SVECTOR* position, SnowTile* tile, void* work);
void SnowSnapCamera(void* work);
void SnowFollowCamera(void* work, s32 mode);

void SnowUpdateCamera(s32 mode) {
    s16 yaw;
    SnowTile* tile = &g_SnowTiles[g_SnowCourse->tiles[g_SnowSegment]];

    yaw = SnowCalcCourseHeading(&g_SnowLocal, tile) & 0xFFF;
    g_SnoboTrackYaw.value = yaw;
    SnowYawMatrix(yaw, &g_SnowTrackMatrix);
    yaw = g_SnowCourse->headings[g_SnowSegment];
    g_SnowSegYaw.value = yaw;
    SnowYawMatrix(yaw, &g_SnowSegmentMatrix);
    SnowCalcCameraTarget(&g_SnowLocal, tile, SNOW_SCRATCH);
    if (mode) {
        SnowFollowCamera(SNOW_SCRATCH, mode);
    } else {
        SnowSnapCamera(SNOW_SCRATCH);
    }
}
