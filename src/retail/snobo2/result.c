//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include <game.h>
#include <akao.h>
#include "../snobo/region.h"
#include "../snobo/run_time.h"
#include "../snobo/track.h"

#define SNOW_CLOCK_X -152
#define SNOW_CLOCK_Y -96

// How long a frame lasts, with a decimal digit in every four bits.
#ifdef SNOW_PAL
#define SNOW_FRAME_TIME 0x200
#else
#define SNOW_FRAME_TIME 0x167
#endif

extern u8 g_SnowBranchSet;
extern u16 g_SnowFrameCounter;
extern SnowTime g_SnowPreviousRunTime;
extern u16 g_SnowSpeedDigits;
#ifdef SNOW_PAL
extern u8 g_SnowRunEnded;
#endif

SnowTime SnowTickTimer(SnowTime time, u16 step);
u16 SnowToBcd(u16 value); // to a decimal digit in every four bits
void SnowDrawTimes(SnowTime time, s16 x, s16 y);
void SnowDrawSpeed(u16 speed, s16 x, s16 y);

// Moves the clock and the speedometer and draws both.
void SnowUpdateClock(void) {
#ifdef SNOW_PAL
    SnowTime time;

#endif
    if (g_SnowRunActive) {
        if (g_SnowBranchSet) {
            g_SnowPreviousRunTime = g_SnowRunTime;
            g_SnowRunTime = SnowTickTimer(g_SnowRunTime, SNOW_FRAME_TIME);
        }
        if (g_SnowFrameCounter & 1) {
            g_SnowSpeedDigits = SnowToBcd(g_SnowRider.speed * 150 / 2048);
        }
    }
#ifdef SNOW_PAL
    time = g_SnowRunTime;
    // A frame has no thousandths here, so make some up while the clock is running.
    if (!g_SnowRunEnded) {
        time.digits.thousandths = time.digits.hundredths;
    }
    SnowDrawTimes(time, SNOW_CLOCK_X, SNOW_CLOCK_Y);
#else
    SnowDrawTimes(g_SnowRunTime, SNOW_CLOCK_X, SNOW_CLOCK_Y);
#endif
    SnowDrawSpeed(g_SnowSpeedDigits, 50, SNOW_CLOCK_Y);
}

// The faster the rider goes, the higher the wind sounds.
void SnowUpdateWindPitch(void) {
    if (!(g_SnowFrameCounter & 0xF)) {
        g_AkaoCmd.opcode = AKAO_SET_TEMPO;
        g_AkaoCmd.params[0] = g_SnowRider.speed >> 5;
        AkaoExec();
    }
}

extern s16 g_SnowBalloonScore;
extern s16 g_SnowCourseIdx;
extern s16 g_SnowParTimes[];

void SnowCalcScore(void) {
    s32 score;
    s32 balloons;
    s32 seconds;
    u32 time;

    score = 30 - g_SnowCrashCount / 3;
    if (score < 0) {
        score = 0;
    }
    g_SnowScore.technique = score;

    time = g_SnowRunTime.value;
    seconds = ((time >> 16) & 0xF) + ((time >> 20) & 0xF) * 10 + ((time >> 24) & 0xF) * 60 + (time >> 28) * 3600;
    score = (seconds - g_SnowParTimes[g_SnowCourseIdx]) >> 1;
    score = 30 - score;
    if (score > 30) {
        score = 30;
    } else if (score < 0) {
        score = 0;
    }
    g_SnowScore.time = score;

    balloons = g_SnowBalloonScore;
    if (balloons > 40) {
        balloons = 40;
    }
    g_SnowScore.balloons = balloons;
    g_SnowScore.total = g_SnowScore.technique + score + balloons;
}

extern s16 g_SnowTimeTrial;
// The Japanese versions have one more limit for each course, and a rank of its own for all the points
// (in the first one on every course but one, in the international one only on the last course).
#ifdef RETAIL_JP
#define SNOW_RANK_LIMITS 9
#define SNOW_RANK_PERFECT (g_SnowCourseIdx != 2 ? 9 : 0)
#define SNOW_RANK_GOOD 10
#define SNOW_RANK_FAIR 11
#define SNOW_RANK_POOR 8
#elif defined(RETAIL_JP_INT)
#define SNOW_RANK_LIMITS 9
#define SNOW_RANK_PERFECT 9
#define SNOW_RANK_PERFECT_LAST 12
#define SNOW_RANK_GOOD 10
#define SNOW_RANK_FAIR 11
#define SNOW_RANK_POOR 8
#else
#define SNOW_RANK_LIMITS 8
#define SNOW_RANK_PERFECT 8
#define SNOW_RANK_GOOD 9
#define SNOW_RANK_FAIR 10
#define SNOW_RANK_POOR 11
#endif

extern u32 g_SnowRankLimits[][SNOW_RANK_LIMITS];

// The rank for the time of a trial, or for the points of a run.
s32 SnowGetRank(void) {
    s32 rank;
    u32 value;
    u32* limit;
    u32(*rows)[SNOW_RANK_LIMITS];

    if (!g_SnowTimeTrial) {
        value = g_SnowScore.total;
        if (value >= 100) {
#ifdef SNOW_RANK_PERFECT_LAST
            if (g_SnowCourseIdx == 3) {
                return SNOW_RANK_PERFECT_LAST;
            }
#endif
            return SNOW_RANK_PERFECT;
        }
        if (value >= 70) {
            return SNOW_RANK_GOOD;
        }
        if (value >= 30) {
            return SNOW_RANK_FAIR;
        }
        return SNOW_RANK_POOR;
    }
    rows = g_SnowRankLimits;
    limit = rows[g_SnowCourseIdx];
    value = g_SnowRunTime.value;
    for (rank = 0; value >= *limit; rank++) {
        limit++;
    }
    return rank;
}

// How long a frame lasts, in ten thousandths of a second.
#ifdef SNOW_PAL
#define SNOW_FRAME_STEP 200
#else
#define SNOW_FRAME_STEP 167
#endif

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
        work->before = SnowToBcd(work->before * SNOW_FRAME_STEP / work->moved);
        g_SnowRunTime = SnowTickTimer(g_SnowPreviousRunTime, work->before);
    }
    g_SnowRunTime.digits.tenThousandths = 0;
}
