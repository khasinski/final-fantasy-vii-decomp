//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "run_time.h"
#include "tile.h"
#include "yaw.h"

typedef struct {
    /* 0x00 */ s16 id;
    /* 0x04 */ s32 args[5];
} SnowAkaoCommand;

typedef struct {
    s16 values[8];
} SnowCamPreset;

#define SNOW_BGM_BASE 0x801FC000

extern SnowAkaoCommand g_AkaoCmd;
extern u8 g_SnowTimerRunning;
extern s16 g_SnowSpeedDisplay;
extern s16 g_SnowShowBalloons;
extern s16 g_SnowPaused;
extern s16 g_SnowCrashCount;
extern s16 g_SnowBalloonCount;
extern s16 g_SnowScoreFlagA;
extern s16 g_SnowScoreFlagB;
extern u8 g_SnowReverbFlag;
extern u8 g_SnowGoalReady;
extern s16 g_SnowCourseId;
extern s16 g_SnowPolyIdx;
extern SnowCamPreset g_SnowCamPreset;
extern SnowCamPreset g_SnowDefaultCamPreset;
extern SVECTOR g_SnowCamRig;
extern SnowPoint g_SnowCamPos;
extern s32 g_SnowBgmOffset;
extern s32 g_SnowAmbienceOffset;

s32 SnowFindSurfacePoly();
void SnowClearSlots(void);
void SnowResetEvents(void);
void SnowClearEffects(void);
void AkaoExec(void);

// Puts the rider in the middle of a segment and starts the music.
void SnowStartRun(s32 courseId, s32 segment, s32 state) {
    SVECTOR local;
    s32 heading;
    MATRIX mat;
    SnowTile* tile;
    SnowCourse* course;

    course = &g_SnowCourses[courseId];
    g_SnowRunTime.value = 0;
    g_SnowTimerRunning = 0;
    g_SnowSpeedDisplay = 0;
    g_SnowShowBalloons = 0;
    g_SnowPaused = 0;
    g_SnowCrashCount = 0;
    g_SnowBalloonCount = 0;
    g_SnowScoreFlagA = 0;
    g_SnowScoreFlagB = 0;
    g_SnowReverbFlag = 0;
    g_SnowGoalReady = 0;
    g_SnowCourseId = courseId;
    g_SnowCourse = course;
    g_SnowSegment = segment;
    tile = &g_SnowTiles[course->tiles[segment]];
    g_SnowCamPreset = g_SnowDefaultCamPreset;
    g_SnowCamRig.vx = 0;
    g_SnowCamRig.vy = 0x800;
    g_SnowCamRig.vz = 0;
    heading = g_SnowCourse->headings[segment];
    SnowYawMatrix(heading, &mat);
    local.vx = (tile->verts[0].pad + tile->verts[2].pad) >> 1;
    local.vy = (tile->verts[3].vy + tile->verts[45].vy) >> 1;
    local.vz = (tile->verts[3].pad + tile->verts[5].pad) >> 1;
    ApplyMatrixSV(&mat, &local, &local);
    g_SnowCamPos.x = g_SnowCourse->points[segment].x;
    g_SnowCamPos.y = g_SnowCourse->points[segment].y;
    g_SnowCamPos.z = g_SnowCourse->points[segment].z;
    g_SnowRider.position.vx = (local.vx + g_SnowCamPos.x) << 12;
    g_SnowRider.position.vy = (local.vy + g_SnowCamPos.y) << 12;
    g_SnowRider.position.vz = (local.vz + g_SnowCamPos.z) << 12;
    g_SnowRider.velocityX = 0;
    g_SnowRider.velocity = 0;
    g_SnowRider.velocityZ = 0;
    g_SnowRider.pad74 = 0;
    g_SnowRider.heading = g_SnowCourse->headings[segment];
    g_SnowRider.pad78 = 0;
    g_SnowRider.tilt.vx = 0;
    g_SnowRider.targetTilt.vx = 0;
    g_SnowRider.tilt.vy = 0;
    g_SnowRider.targetTilt.vy = 0;
    g_SnowRider.tilt.vz = 0;
    g_SnowRider.targetTilt.vz = 0;
    g_SnowRider.state.value = state;
    local.vx = g_SnowRider.position.vx >> 12;
    local.vy = g_SnowRider.position.vy >> 12;
    local.vz = g_SnowRider.position.vz >> 12;
    // The original leaves out the work area.
    g_SnowPolyIdx = SnowFindSurfacePoly(&local, tile);
    SnowClearSlots();
    SnowResetEvents();
    SnowClearEffects();
    g_AkaoCmd.id = 0x10;
    g_AkaoCmd.args[0] = g_SnowBgmOffset + SNOW_BGM_BASE;
    AkaoExec();
    g_AkaoCmd.id = 0xC0;
    g_AkaoCmd.args[0] = 0x7F;
    AkaoExec();
    g_AkaoCmd.id = 0xD8;
    g_AkaoCmd.args[0] = 0;
    AkaoExec();
    g_AkaoCmd.id = 0x23;
    g_AkaoCmd.args[0] = 0x40;
    g_AkaoCmd.args[1] = 0;
    g_AkaoCmd.args[2] = 0;
    g_AkaoCmd.args[3] = 0;
    g_AkaoCmd.args[4] = 0;
    AkaoExec();
    g_AkaoCmd.id = 0xB8;
    g_AkaoCmd.args[0] = 0x7F;
    AkaoExec();
    g_AkaoCmd.id = 0xBC;
    g_AkaoCmd.args[0] = 0;
    AkaoExec();
    g_AkaoCmd.id = 0x10;
    g_AkaoCmd.args[0] = g_SnowAmbienceOffset + SNOW_BGM_BASE;
    AkaoExec();
    g_AkaoCmd.id = 0xC2;
    g_AkaoCmd.args[0] = 300;
    g_AkaoCmd.args[1] = 0;
    g_AkaoCmd.args[2] = 0x7F;
    AkaoExec();
}
