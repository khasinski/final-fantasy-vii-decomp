//! PSYQ=3.3 CC1=2.6.3

#include "fist.h"

void MagicStartBoth(s32 targetMask, s32 caster) {
    g_MagicFlightTime = 6;
    g_MagicBothFists = 1;
    MagicLaunch(targetMask, caster);
}

void MagicStart(s32 targetMask, s32 caster) {
    g_MagicFlightTime = 6;
    MagicLaunch(targetMask, caster);
}
