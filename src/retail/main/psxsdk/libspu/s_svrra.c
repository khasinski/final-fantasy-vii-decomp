//! PSYQ=3.5
#include "libspu_private.h"

void SpuSetVoiceRRAttr(s32 vNum, u16 RR, long RRmode) {
    u16 x;
    s32 modeBits;

    modeBits = 0;
    if (RRmode != 3) {
        modeBits = (RRmode == 7) << 5;
    }

    x = SPUR_RAW(vNum * 8 + 5);
    x &= 0xFFC0;
    x |= RR | modeBits;

    SPUW_RAW(vNum * 8 + 5, x);
    wait_for_register();
}
