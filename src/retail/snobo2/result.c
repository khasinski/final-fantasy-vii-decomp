//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include <game.h>
#include <akao.h>
#include "../snobo/region.h"
#include "../snobo/run_time.h"
#include "../snobo/track.h"
#include "finish.h"
#include "records.h"

#define SNOW_CLOCK_X -152
#define SNOW_CLOCK_Y -96

// How long a frame lasts, with a decimal digit in every four bits.
#ifdef SNOW_PAL
#define SNOW_FRAME_DIGITS 0x200
#else
#define SNOW_FRAME_DIGITS 0x167
#endif

SnowTime SnowTickTimer(SnowTime time, u16 step);
void SnowDrawTimes(SnowTime time, s16 x, s16 y);
void SnowDrawSpeed(u16 speed, s16 x, s16 y);

// Moves the clock and the speedometer and draws both.
void SnowUpdateHud(void) {
#ifdef SNOW_PAL
    SnowTime time;

#endif
    if (g_SnowRunActive) {
        if (g_SnowTimerRunning) {
            g_SnowPreviousRunTime = g_SnowRunTime;
            g_SnowRunTime = SnowTickTimer(g_SnowRunTime, SNOW_FRAME_DIGITS);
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

// The faster the rider goes, the faster the music plays.
void SnowUpdateMusicTempo(void) {
    if (!(g_SnowFrameCounter & 0xF)) {
        g_AkaoCmd.opcode = AKAO_SET_TEMPO;
        g_AkaoCmd.params[0] = g_SnowRider.speed >> 5;
        AkaoExec();
    }
}

s16 g_SnowParTimes[SNOW_COURSES] = {90, 105, 120}; // seconds

void SnowCalcRunScore(void) {
    s32 score;
    s32 balloons;
    s32 seconds;
    u32 time;

    score = 30 - g_SnowCrashCount / 3;
    if (score < 0) {
        score = 0;
    }
    g_SnowScore[SNOW_SCORE_TECHNIQUE] = score;

    time = g_SnowRunTime.value;
    seconds = SNOW_SECONDS(time);
    score = (seconds - g_SnowParTimes[g_SnowCourseChoice - 1]) >> 1;
    score = 30 - score;
    if (score > 30) {
        score = 30;
    } else if (score < 0) {
        score = 0;
    }
    g_SnowScore[SNOW_SCORE_TIME] = score;

    balloons = g_SnowBalloonScore;
    if (balloons > 40) {
        balloons = 40;
    }
    g_SnowScore[SNOW_SCORE_BALLOONS] = balloons;
    g_SnowScore[SNOW_SCORE_TOTAL] = g_SnowScore[SNOW_SCORE_TECHNIQUE] + score + balloons;
}

// The ranks are the numbers of g_SnowRankPictures. Those of a trial come first, one for each limit. Those for the
// points of a run have the names of their pictures, but the one for all the points says "COOL!".
// The Japanese versions have one more limit for each course, and its picture, which scolds, stands for BAD too. The
// others say "passed" for GOOD, "do your best" for AWFUL and "never reached before" for all the points. For these the
// first release shows the best rank of a trial on the second course, and the international one has another picture on
// the last course.
#ifdef RETAIL_JP
#define SNOW_RANK_LIMITS 9
#define SNOW_RANK_PERFECT (g_SnowCourseChoice != 2 ? 9 : 0)
#define SNOW_RANK_GOOD 10
#define SNOW_RANK_AWFUL 11
#define SNOW_RANK_BAD 8
#elif defined(RETAIL_JP_INT)
#define SNOW_RANK_LIMITS 9
#define SNOW_RANK_PERFECT 9
#define SNOW_RANK_PERFECT_LAST 12
#define SNOW_RANK_GOOD 10
#define SNOW_RANK_AWFUL 11
#define SNOW_RANK_BAD 8
#else
#define SNOW_RANK_LIMITS 8
#define SNOW_RANK_PERFECT 8
#define SNOW_RANK_GOOD 9
#define SNOW_RANK_AWFUL 10
#define SNOW_RANK_BAD 11
#endif

// The time that every rank has to beat, in decimal digits like SnowTime.
#define LIMIT(minutes, seconds) 0x##minutes##seconds##0000
#define NO_LIMIT 0xFFFFFFFF
u32 g_SnowRankLimits[SNOW_COURSES][SNOW_RANK_LIMITS] = {
#ifdef SNOW_PAL
    {LIMIT(1, 02), LIMIT(1, 05), LIMIT(1, 07), LIMIT(1, 12), LIMIT(1, 18), LIMIT(1, 30), LIMIT(1, 45), NO_LIMIT},
    {LIMIT(1, 19), LIMIT(1, 24), LIMIT(1, 28), LIMIT(1, 30), LIMIT(1, 45), LIMIT(2, 00), LIMIT(2, 15), NO_LIMIT},
    {LIMIT(1, 24), LIMIT(1, 30), LIMIT(1, 36), LIMIT(1, 42), LIMIT(1, 54), LIMIT(2, 10), LIMIT(2, 30), NO_LIMIT},
#elif defined(SNOW_JAPAN)
    {LIMIT(0, 52), LIMIT(0, 53), LIMIT(0, 54), LIMIT(0, 55), LIMIT(1, 00), LIMIT(1, 05), LIMIT(1, 15), LIMIT(1, 30),
     NO_LIMIT},
    {LIMIT(1, 06), LIMIT(1, 08), LIMIT(1, 10), LIMIT(1, 12), LIMIT(1, 15), LIMIT(1, 20), LIMIT(1, 40), LIMIT(2, 00),
     NO_LIMIT},
    {LIMIT(1, 13), LIMIT(1, 15), LIMIT(1, 17), LIMIT(1, 21), LIMIT(1, 25), LIMIT(1, 35), LIMIT(1, 50), LIMIT(2, 10),
     NO_LIMIT},
#else
    {LIMIT(0, 52), LIMIT(0, 54), LIMIT(0, 56), LIMIT(1, 00), LIMIT(1, 05), LIMIT(1, 15), LIMIT(1, 30), NO_LIMIT},
    {LIMIT(1, 06), LIMIT(1, 10), LIMIT(1, 13), LIMIT(1, 16), LIMIT(1, 20), LIMIT(1, 40), LIMIT(2, 00), NO_LIMIT},
    {LIMIT(1, 10), LIMIT(1, 15), LIMIT(1, 20), LIMIT(1, 25), LIMIT(1, 35), LIMIT(1, 50), LIMIT(2, 10), NO_LIMIT},
#endif
};

// The rank for the time of a trial, or for the points of a run.
s32 SnowGetRank(void) {
    s32 rank;
    u32 value;
    u32* limit;
    u32(*rows)[SNOW_RANK_LIMITS];

    if (!g_SnowTimeTrial) {
        value = g_SnowScore[SNOW_SCORE_TOTAL];
        if (value >= 100) {
#ifdef SNOW_RANK_PERFECT_LAST
            if (g_SnowCourseChoice == 3) {
                return SNOW_RANK_PERFECT_LAST;
            }
#endif
            return SNOW_RANK_PERFECT;
        }
        if (value >= SNOW_OPENING_SCORE) {
            return SNOW_RANK_GOOD;
        }
        if (value >= 30) {
            return SNOW_RANK_AWFUL;
        }
        return SNOW_RANK_BAD;
    }
    rows = g_SnowRankLimits - 1; // the courses count from 1
    limit = rows[g_SnowCourseChoice];
    value = g_SnowRunTime.value;
    for (rank = 0; value >= *limit; rank++) {
        limit++;
    }
    return rank;
}

// How long a frame lasts, in ten thousandths of a second.
#ifdef SNOW_PAL
#define SNOW_FRAME_TIME 200
#else
#define SNOW_FRAME_TIME 167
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
        work->before = SnowToBcd(work->before * SNOW_FRAME_TIME / work->moved);
        g_SnowRunTime = SnowTickTimer(g_SnowPreviousRunTime, work->before);
    }
    g_SnowRunTime.digits.tenThousandths = 0;
}
