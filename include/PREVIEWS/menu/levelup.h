#ifndef MENU_LEVELUP_H
#define MENU_LEVELUP_H

#include <common.h>

#ifndef LEVEL_BAR_WIDTH
#define LEVEL_BAR_WIDTH 61
#endif

// A character being levelled up (shared by namemenu and batres).
// Stats 0..5 are the primary stats, 6 is HP and 7 is MP, in SavePartyMember order.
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
