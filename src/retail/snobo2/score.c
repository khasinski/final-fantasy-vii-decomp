//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include "../snobo/run_time.h"

typedef struct {
    s16 technique;
    s16 time;
    s16 balloons;
    s16 total;
} SnowScore;

extern SnowScore g_SnowScore;
extern s16 g_SnowTurnCount;
extern s16 g_Snow2BalloonScore;
extern s16 g_Snow2CourseIdx;
extern s16 g_SnowParTimes[];

void Snow2CalcScore(void) {
    s32 score;
    s32 balloons;
    s32 seconds;
    u32 time;

    score = 30 - g_SnowTurnCount / 3;
    if (score < 0) {
        score = 0;
    }
    g_SnowScore.technique = score;

    time = g_SnowRunTime.value;
    seconds = ((time >> 16) & 0xF) + ((time >> 20) & 0xF) * 10 + ((time >> 24) & 0xF) * 60 + (time >> 28) * 3600;
    score = (seconds - g_SnowParTimes[g_Snow2CourseIdx]) >> 1;
    score = 30 - score;
    if (score > 30) {
        score = 30;
    } else if (score < 0) {
        score = 0;
    }
    g_SnowScore.time = score;

    balloons = g_Snow2BalloonScore;
    if (balloons > 40) {
        balloons = 40;
    }
    g_SnowScore.balloons = balloons;
    g_SnowScore.total = g_SnowScore.technique + score + balloons;
}
