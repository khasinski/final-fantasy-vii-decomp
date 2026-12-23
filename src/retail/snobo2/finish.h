#ifndef RETAIL_SNOW_FINISH_H
#define RETAIL_SNOW_FINISH_H

#include <common.h>

typedef struct {
    /* 0x00 */ s32 timer; // of every state, also before the run
    /* 0x04 */ s32 newRecord;
    /* 0x08 */ s32 choice;
    /* 0x0C */ s32 bannerFrame;
    /* 0x10 */ s32 newRank;
    /* 0x14 */ s32 rank;
    /* 0x18 */ u32 held;
    /* 0x1C */ u32 pressed;
} SnowFinish;

extern SnowFinish g_SnowFinish;
extern u8 g_SnowRunning; // cleared to leave the minigame
extern u8 g_SnowGhostEnabled;
extern s16 g_SnowTimeTrial; // a trial against the time
extern s16 g_SnowCourseIdx; // from 1, 0 before the choice
extern void (*g_SnowMainState)(void);

#endif
