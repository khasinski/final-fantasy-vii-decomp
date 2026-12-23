//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include "../snobo/run_time.h"
#include "../snobo/track.h"

#define SNOW_FRAME_STEP 167 // a sixtieth of a second

extern s16 g_SnowCourseId;
extern VECTOR g_SnowSavedPosition;
extern SnowTime g_SnowPreviousRunTime;

SnowTime SnowTickTimer(SnowTime time, u16 step);
u16 SnowEvalMaskTable(u16 value); // to a decimal digit in every four bits

// The rider passes the goal between two frames. Adds only the part of the last frame before it to the time.
void SnowFinishRunTime(void) {
    SnowTrackWork* work = SNOW_TRACK_WORK;

    work->courseId = g_SnowCourseId;
    work->segment = g_SnowSegment;
    work->course = g_SnowCourse;
    work->world.vx = g_SnowSavedPosition.vx >> 12;
    work->world.vz = g_SnowSavedPosition.vz >> 12;
    SnowEnterSegment(work, work->segment);
    work->before = work->local.vz;

    work->world.vx = g_SnowRider.position.vx >> 12;
    work->world.vz = g_SnowRider.position.vz >> 12;
    SnowEnterSegment(work, work->segment);
    work->after = work->local.vz;
    work->moved = abs(work->before - work->after);
    if (work->moved) {
        work->before = SnowEvalMaskTable(work->before * SNOW_FRAME_STEP / work->moved);
        g_SnowRunTime = SnowTickTimer(g_SnowPreviousRunTime, work->before);
    }
    g_SnowRunTime.digits.tenThousandths = 0;
}
