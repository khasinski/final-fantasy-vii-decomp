#ifndef RETAIL_SNOW_RECORDS_H
#define RETAIL_SNOW_RECORDS_H

#include <common.h>

#define SNOW_COURSES 3

// The part of the save map that keeps the records of the snowboard game.
typedef struct {
    /* 0x00 */ u8 times[SNOW_COURSES][4];
    /* 0x0C */ u8 scores[SNOW_COURSES];
    /* 0x0F */ u8 rider; // number of the character who rides
} SnowSavedRecords;

extern SnowSavedRecords g_SnowSavedRecords;

#endif
