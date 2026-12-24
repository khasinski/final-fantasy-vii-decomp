//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "run.h"
#include "run_time.h"

// Before the first fork, because the balloons at the start of some later courses depend on the score.
#define SNOW_SCORE_SECTION 278

extern s16 g_SnowTechScore;
extern s16 g_SnowTimeScore;

// Scores the run once, when the rider reaches that section.
void SnowScoreBeforeFork(void) {
    if (!g_SnowRunScored && g_SnowCurSec == SNOW_SCORE_SECTION) {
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

    t = g_SnowRunTime.value;
    secs = SNOW_SECONDS(t);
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
    g_SnowRunScored = 1;
    g_SnowRunScoredCopy = 1;
    g_SnowTotalScore = g_SnowTechScore + score + bal;
}
