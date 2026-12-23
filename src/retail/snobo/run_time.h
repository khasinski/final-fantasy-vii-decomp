#ifndef RETAIL_SNOW_RUN_TIME_H
#define RETAIL_SNOW_RUN_TIME_H

#include <common.h>

// Decimal digits of the time of a run, from 100 microseconds up.
typedef struct {
    u32 tenThousandths : 4;
    u32 thousandths : 4;
    u32 hundredths : 4;
    u32 tenths : 4;
    u32 seconds : 4;
    u32 tensOfSeconds : 4;
    u32 minutes : 4;
    u32 tensOfMinutes : 4;
} SnowTimeDigits;

// The bytes in which the save map keeps a time.
typedef struct {
    u32 byte0 : 8;
    u32 byte1 : 8;
    u32 byte2 : 8;
    u32 byte3 : 8;
} SnowTimeBytes;

typedef union {
    SnowTimeDigits digits;
    SnowTimeBytes bytes;
    u32 value;
} SnowTime;

extern SnowTime g_SnowRunTime;
extern SnowTime g_SnowPreviousRunTime;

// The whole seconds of a time that was read as a word.
#define SNOW_SECONDS(time)                                                                                             \
    ((((time) >> 16) & 0xF) + (((time) >> 20) & 0xF) * 10 + (((time) >> 24) & 0xF) * 60 + ((time) >> 28) * 3600)

#ifdef SNOW_SECOND_COURSE
// The lines of the score. The best one so far comes after them on the screen.
enum {
    SNOW_SCORE_TECHNIQUE,
    SNOW_SCORE_TIME,
    SNOW_SCORE_BALLOONS,
    SNOW_SCORE_TOTAL,
    SNOW_SCORE_COUNT
};

extern s16 g_SnowScore[SNOW_SCORE_COUNT];
#endif

#endif
