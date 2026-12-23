//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "run_time.h"
#include "tile.h"
#include "yaw.h"

typedef struct {
    s16 values[8];
} SnowCamPreset;

extern s16 g_SnowCourseId;
extern s16 g_SnowPolyIdx;
extern SnowCamPreset g_SnowCamPreset;
extern SnowCamPreset g_SnowDefaultCamPreset;
extern SVECTOR g_SnowCamRig;
extern SnowPoint g_SnowCamPos;

#ifdef SNOW_SECOND_COURSE
typedef struct {
    /* 0x00 */ s16 valid;
    /* 0x02 */ s16 frame;
    /* 0x04 */ s16 pad04[2];
    /* 0x08 */ void* frames;
#ifndef RETAIL_JP
    /* 0x0C */ SnowTime time;
#endif
} SnowGhost;

extern SnowGhost g_SnowGhosts[4];
extern SnowTime g_SnowPreviousRunTime;
extern s16 g_Snow2FinishFlag;
extern u8 g_Snow2BranchSet;
extern s16 g_SnowSpeedDigits;
extern s16 g_SnowDoubleVSync;
extern s16 g_SnowUnusedCount;
extern s16 g_SnowTurnCount;
extern s16 g_Snow2BalloonScore;
extern s16 g_Snow2SpecialFlag;
extern s16 g_Snow2CourseIdx;
extern s16 g_SnoboTrackYaw;
extern s16 g_SnowSegYaw;
extern u8 g_Snow2GhostEnabled;
extern s32 g_Snow2Fade;
extern u8 g_SnowBestScores[3];
extern u8 g_SnowShortcutOpen206;
extern u8 g_SnowShortcutOpen421;
#else
typedef struct {
    /* 0x00 */ s16 id;
    /* 0x04 */ s32 args[5];
} SnowAkaoCommand;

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
extern s32 g_SnowBgmOffset;
extern s32 g_SnowAmbienceOffset;
#endif

s32 SnowFindSurfacePoly();
void SnowClearSlots(void);
void SnowResetEvents(void);
void SnowClearEffects(void);
#ifdef SNOW_SECOND_COURSE
void SnowResetScript(void);
void SnowInitHud(void);
#else
void AkaoExec(void);
#endif

// Puts the rider in the middle of a segment. The first course starts the music here too.
void SnowStartRun(s32 courseId, s32 segment, s32 state) {
    SVECTOR local;
    s32 heading;
    MATRIX mat;
    SnowTile* tile;
    SnowCourse* course;

    course = &g_SnowCourses[courseId];
    g_SnowRunTime.value = 0;
#ifdef SNOW_SECOND_COURSE
    g_SnowPreviousRunTime.value = 0;
    g_Snow2FinishFlag = 0;
    g_Snow2BranchSet = 0;
    g_SnowSpeedDigits = 0;
    g_SnowDoubleVSync = 0;
    g_SnowUnusedCount = 0;
    g_SnowTurnCount = 0;
    g_Snow2BalloonScore = 0;
    g_Snow2SpecialFlag = 0;
    g_Snow2CourseIdx = 0;
#else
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
#endif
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
#ifdef SNOW_SECOND_COURSE
    g_SnowRider.speed = 0;
#endif
    local.vx = g_SnowRider.position.vx >> 12;
    local.vy = g_SnowRider.position.vy >> 12;
    local.vz = g_SnowRider.position.vz >> 12;
    // The original leaves out the work area.
    g_SnowPolyIdx = SnowFindSurfacePoly(&local, tile);
    SnowClearSlots();
    SnowResetEvents();
    SnowClearEffects();
#ifdef SNOW_SECOND_COURSE
    SnowResetScript();
    SnowInitHud();
    g_SnowGhosts[1].frame = -1;
    g_SnowGhosts[2].frame = -1;
    g_SnowGhosts[3].frame = -1;
    g_SnowGhosts[0].frame = 0;
    g_SnowGhosts[0].pad04[0] = 0;
    g_SnoboTrackYaw = 0;
    g_SnowSegYaw = 0;
    g_Snow2GhostEnabled = 0;
    g_Snow2Fade = 0;
    g_SnowShortcutOpen206 = g_SnowBestScores[0] < 70;
    g_SnowShortcutOpen421 = g_SnowBestScores[1] < 70;
#else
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
#endif
}
