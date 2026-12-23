//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "common.h"

#define SNOW_GOAL_SECTION 278

extern s16 g_SnowCurSec;
extern s16 g_SnowCrashCount;
extern u32 g_SnowRunTime;
extern s16 g_SnowTechScore;
extern s16 g_SnowTimeScore;
extern s16 g_SnowBalloonCount;
extern s16 g_SnowBalloonScore;
extern s16 g_SnowScoreFlagA;
extern s16 g_SnowScoreFlagB;
extern s16 g_SnowTotalScore;

void SnowCalcRunScore(void);

// Scores the run once, when the rider passes the goal.
void SnowCheckGoal(void) {
    if (!g_SnowScoreFlagA && g_SnowCurSec == SNOW_GOAL_SECTION) {
        SnowCalcRunScore();
    }
}

void SnowCalcRunScore(void) {
    s32 score;
    u32 t;
    s32 secs;
    s32 bal;

    score = 30 - g_SnowCrashCount;
    if (score < 0) {
        score = 0;
    }
    g_SnowTechScore = score;

    t = g_SnowRunTime;
    secs = ((t >> 16) & 0xF) + ((t >> 20) & 0xF) * 10 + ((t >> 24) & 0xF) * 60 +
           (t >> 28) * 3600;
    score = 30 - ((secs - 120) >> 1);
    if (score > 30) {
        score = 30;
    } else if (score < 0) {
        score = 0;
    }
    g_SnowTimeScore = score;

    bal = g_SnowBalloonCount;
    if (bal > 40) {
        bal = 40;
    }
    g_SnowBalloonScore = bal;
    g_SnowScoreFlagA = 1;
    g_SnowScoreFlagB = 1;
    g_SnowTotalScore = g_SnowTechScore + score + bal;
}
