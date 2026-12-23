#ifndef CHOCOBO_RACE_MODE_H
#define CHOCOBO_RACE_MODE_H

#include <common.h>

typedef struct {
    /* 0x00 */ s32 unk0; // g_ChocoboPlayerRacing
    /* 0x04 */ u8 unk4[0x18];
    /* 0x1C */ s32 raceStarted; // Set on frame 60.
} ChocoboModeFlags;

extern ChocoboModeFlags g_ChocoboModeFlags;

#endif
