//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>

extern s16 g_SnowAnimState;
extern s32 g_SnowSpeed;

void SnowPlaySfx(s32 ch, s32 sfx, s32 vol);

void SnowStartJumpSfx(void) {
    s32 spd;

    g_SnowAnimState = 0xB;
    spd = g_SnowSpeed;
    if (spd < 0) {
        spd = -spd;
    }
    if (spd <= 0x3FFFF) {
        spd = 0x40000;
    }
    g_SnowSpeed = spd;
    SnowPlaySfx(2, 0x10C, 0);
}
