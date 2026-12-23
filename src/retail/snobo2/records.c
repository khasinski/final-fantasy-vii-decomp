//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include "../snobo/run_time.h"

#define SNOW_COURSES 3
#define SNOW_RANKS 5

typedef union {
    struct {
        u32 byte0 : 8;
        u32 byte1 : 8;
        u32 byte2 : 8;
        u32 byte3 : 8;
    } bytes;
    u32 value;
} SnowPackedTime;

// The part of the save map that keeps the records of the snowboard game.
typedef struct {
    u8 times[SNOW_COURSES][4];
    u8 scores[SNOW_COURSES];
} SnowSavedRecords;

extern SnowSavedRecords g_SnowSavedRecords;
extern SnowPackedTime g_SnowBestTimes[SNOW_COURSES];
extern u8 g_SnowBestScores[SNOW_COURSES];
extern SnowPackedTime g_SnowRankTimes[SNOW_COURSES][SNOW_RANKS]; // best first, 0 for an empty place
extern s16 g_SnowCourseIdx;                         // from 1

void SnowLoadRecords(void) {
    SnowPackedTime time;
    s32 course;
    s32 rank;
    SnowSavedRecords* saved = &g_SnowSavedRecords;

    for (course = 0; course < SNOW_COURSES; course++) {
        time.bytes.byte0 = saved->times[course][0];
        time.bytes.byte1 = saved->times[course][1];
        time.bytes.byte2 = saved->times[course][2];
        time.bytes.byte3 = saved->times[course][3];
        g_SnowBestTimes[course] = time;
        g_SnowBestScores[course] = *(saved->scores + course);
    }
    for (course = 0; course < SNOW_COURSES; course++) {
        g_SnowRankTimes[course][0] = g_SnowBestTimes[course];
        for (rank = 1; rank < SNOW_RANKS; rank++) {
            g_SnowRankTimes[course][rank].value = 0;
        }
    }
}

void SnowStoreRecords(void) {
    SnowPackedTime time;
    s32 course;
    SnowSavedRecords* saved = &g_SnowSavedRecords;

    for (course = 0; course < SNOW_COURSES; course++) {
        time = g_SnowBestTimes[course];
        saved->times[course][0] = time.bytes.byte0;
        saved->times[course][1] = time.bytes.byte1;
        saved->times[course][2] = time.bytes.byte2;
        saved->times[course][3] = time.bytes.byte3;
        *(saved->scores + course) = g_SnowBestScores[course];
    }
}

// Ends a scored run.
void SnowPrepareFinishB(void) {
    s32 course = g_SnowCourseIdx - 1;

    if (g_SnowBestTimes[course].value == 0 || g_SnowRunTime.value < g_SnowBestTimes[course].value) {
        g_SnowBestTimes[course].value = g_SnowRunTime.value;
    }
    if (g_SnowBestScores[course] < g_SnowScore.total) {
        g_SnowBestScores[course] = g_SnowScore.total;
    }
}

// Ends a time trial. Returns the place of the time among the best ones.
s32 SnowPrepareFinishA(void) {
    s32 rank;
    s32 i;
    u32 time = g_SnowRunTime.value;
    SnowPackedTime* times = g_SnowRankTimes[g_SnowCourseIdx - 1];

    for (rank = 0; rank < SNOW_RANKS; rank++) {
        if (times[rank].value == 0 || time < times[rank].value) {
            break;
        }
    }
    if (rank < SNOW_RANKS) {
        for (i = SNOW_RANKS - 2; i >= rank; i--) {
            times[i + 1] = times[i];
        }
        times[rank].value = time;
        if (rank == 0) {
            g_SnowBestTimes[g_SnowCourseIdx - 1].value = time;
        }
    }
    return rank;
}
