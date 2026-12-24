#ifndef MENU_LEVELUP_H
#define MENU_LEVELUP_H

#include <game.h>

#define MAX_EXP 999999999

#ifndef LEVEL_BAR_WIDTH
#define LEVEL_BAR_WIDTH 61
#endif

// The entries of LevelUpRow.stat, baseStat and curve after those of StatIndex up to STAT_LUCK
enum { ROW_HP = STAT_LUCK + 1, ROW_MP, CURVE_EXP };

// A character being levelled up (shared by namemenu and batres).
typedef struct {
    s32 tier; // level bracket, 0..7, indexes the growth curve
    u8 charId;
    u8 level;
    u8 pad[2];
    u16 baseStat[8];
    u16 stat[8];
    u8* curve;
    u32 expStart;
    u32 exp;
    s32 expGain;
    s32 startLevelExp;
    s32 nextLevelExp[16];
    u32 expLevelStart;
    u32 expLevelEnd;
} LevelUpRow;

#endif
