//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include <game.h>
#include <akao.h>
#include "run_time.h"
#include "camera.h"
#include "yaw.h"
#ifdef SNOW_SECOND_COURSE
#include "../snobo2/finish.h"
#include "../snobo2/ghost.h"
#include "../snobo2/records.h"
#endif

#define SNOW_OPENING_SCORE 70

s32 SnowFindSurfacePoly();
void SnowClearSpray(void);
void SnowResetEvents(void);
void SnowClearProps(void);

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
    g_SnowTimeTrial = 0;
    g_SnowTimerRunning = 0;
    g_SnowSpeedDigits = 0;
    g_SnowPaused = 0;
    g_SnowCloudTimer = 0;
    g_SnowCrashCount = 0;
    g_SnowBalloonScore = 0;
    g_SnowDoublePush = 0;
    g_SnowCourseChoice = 0;
#else
    g_SnowTimerRunning = 0;
    g_SnowSpeedDigits = 0;
    g_SnowPaused = 0;
    g_SnowCloudTimer = 0;
    g_SnowCrashCount = 0;
    g_SnowBalloonCount = 0;
    g_SnowRunScored = 0;
    g_SnowRunScoredCopy = 0;
    g_SnowMusicQuiet = 0;
    g_SnowGoalReady = 0;
#endif
    g_SnowCourseId = courseId;
    g_SnowCourse = course;
    g_SnowSegment = segment;
    tile = &g_SnowTiles[course->tiles[segment]];
    g_SnowCamPreset = g_SnowDefaultCamPreset;
    g_SnowCamRig.rot.vx = 0;
    g_SnowCamRig.rot.vy = 0x800;
    g_SnowCamRig.rot.vz = 0;
    heading = g_SnowCourse->headings[segment];
    SnowYawMatrix(heading, &mat);
    local.vx = (tile->verts[0].pad + tile->verts[2].pad) >> 1;
    local.vy = (tile->verts[SNOW_ROW / 2].vy + tile->verts[SNOW_TILE_VERTS - SNOW_ROW + SNOW_ROW / 2].vy) >> 1;
    local.vz = (tile->verts[3].pad + tile->verts[5].pad) >> 1;
    ApplyMatrixSV(&mat, &local, &local);
    g_SnowViewOrigin.x = g_SnowCourse->points[segment].x;
    g_SnowViewOrigin.y = g_SnowCourse->points[segment].y;
    g_SnowViewOrigin.z = g_SnowCourse->points[segment].z;
    g_SnowRider.position.vx = (local.vx + g_SnowViewOrigin.x) << 12;
    g_SnowRider.position.vy = (local.vy + g_SnowViewOrigin.y) << 12;
    g_SnowRider.position.vz = (local.vz + g_SnowViewOrigin.z) << 12;
    g_SnowRider.velocity.vx = 0;
    g_SnowRider.velocity.vy = 0;
    g_SnowRider.velocity.vz = 0;
    g_SnowRider.pitch = 0;
    g_SnowRider.heading = g_SnowCourse->headings[segment];
    g_SnowRider.roll = 0;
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
    SnowClearSpray();
    SnowResetEvents();
    SnowClearProps();
#ifdef SNOW_SECOND_COURSE
    SnowResetScript();
    SnowInitHud();
    g_SnowGhosts[1].frame = -1;
    g_SnowGhosts[2].frame = -1;
    g_SnowGhosts[3].frame = -1;
    g_SnowGhosts[0].frame = 0;
    g_SnowGhosts[0].frameCount = 0;
    g_SnowTrackYaw = 0;
    g_SnowSegYaw = 0;
    g_SnowRunEnded = 0;
    g_SnowFinish.timer = 0;
    // A good score on one course opens the next. The numbers are those of the pieces behind the two forks.
    g_SnowCourses[2].closed = g_SnowBestScores[0] < SNOW_OPENING_SCORE;
    g_SnowCourses[4].closed = g_SnowBestScores[1] < SNOW_OPENING_SCORE;
#else
    g_AkaoCmd.opcode = AKAO_PLAY_MUSIC;
    g_AkaoCmd.params[0] = g_SnowBgmOffset + SNOW_SOUND_BUFFER;
    AkaoExec();
    g_AkaoCmd.opcode = AKAO_VOLUME_SET;
    g_AkaoCmd.params[0] = AKAO_VOL_MAX;
    AkaoExec();
    g_AkaoCmd.opcode = AKAO_SET_TEMPO_AND_PITCH;
    g_AkaoCmd.params[0] = 0;
    AkaoExec();
    g_AkaoCmd.opcode = AKAO_PLAY_FOUR_SOUNDS;
    g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
    g_AkaoCmd.params[1] = 0;
    g_AkaoCmd.params[2] = 0;
    g_AkaoCmd.params[3] = 0;
    g_AkaoCmd.params[4] = 0;
    AkaoExec();
    g_AkaoCmd.opcode = AKAO_SET_ALL_VOL_BALANCE;
    g_AkaoCmd.params[0] = AKAO_VOL_MAX;
    AkaoExec();
    g_AkaoCmd.opcode = AKAO_SET_ALL_PITCH;
    g_AkaoCmd.params[0] = 0;
    AkaoExec();
    g_AkaoCmd.opcode = AKAO_PLAY_MUSIC;
    g_AkaoCmd.params[0] = g_SnowAmbienceOffset + SNOW_SOUND_BUFFER;
    AkaoExec();
    g_AkaoCmd.opcode = AKAO_VOL_SLIDE_BETWEEN_TARGETS;
    g_AkaoCmd.params[0] = 300;
    g_AkaoCmd.params[1] = 0;
    g_AkaoCmd.params[2] = AKAO_VOL_MAX;
    AkaoExec();
#endif
}
