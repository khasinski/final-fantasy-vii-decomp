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
extern s16 g_Snow2CourseIdx;
extern s16 g_Snow2FinishFlag;
// The Japanese versions have one more limit for each course, and a rank of its own for all the points
// (in the first one on every course but one, in the international one only on the last course).
#ifdef RETAIL_JP
#define SNOW_RANK_LIMITS 9
#define SNOW_RANK_PERFECT (g_Snow2CourseIdx != 2 ? 9 : 0)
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
s32 Snow2GetRank(void) {
    s32 rank;
    u32 value;
    u32* limit;
    u32(*rows)[SNOW_RANK_LIMITS];

    if (!g_Snow2FinishFlag) {
        value = g_SnowScore.total;
        if (value >= 100) {
#ifdef SNOW_RANK_PERFECT_LAST
            if (g_Snow2CourseIdx == 3) {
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
    limit = rows[g_Snow2CourseIdx];
    value = g_SnowRunTime.value;
    for (rank = 0; value >= *limit; rank++) {
        limit++;
    }
    return rank;
}
