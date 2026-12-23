#ifndef RETAIL_SNOW_RECORDS_H
#define RETAIL_SNOW_RECORDS_H

#include "../snobo/run_time.h"

#define SNOW_COURSES 3
#define SNOW_RANKS 5

// The part of the save map that keeps the records of the snowboard game.
typedef struct {
    /* 0x00 */ u8 times[SNOW_COURSES][4];
    /* 0x0C */ u8 scores[SNOW_COURSES];
    /* 0x0F */ u8 rider; // number of the character who rides
} SnowSavedRecords;

extern SnowSavedRecords g_SnowSavedRecords;

// Of every course. The records begin with the best time, 0 stands for an empty place.
extern u8 g_SnowBestScores[SNOW_COURSES];
extern SnowTime g_SnowBestTimes[SNOW_COURSES];
extern SnowTime g_SnowRecords[SNOW_COURSES][SNOW_RANKS];

#endif
