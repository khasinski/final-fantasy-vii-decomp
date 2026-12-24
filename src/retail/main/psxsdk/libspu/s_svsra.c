//! PSYQ=3.5
#include "libspu_private.h"

void SpuSetVoiceSRAttr(s32 vNum, u16 SR, long SRmode) {
    s32 modeBits;
    u16 x;
    int y;

    modeBits = 0x100;
    y = vNum * 8;
    switch (SRmode) {
    case 1:
        modeBits = 0;
        break;
    case 5:
        modeBits = 0x200;
        break;
    case 7:
        modeBits = 0x300;
        break;
    }
    x = SPUR_RAW(y + 5);
    x &= 0x3F;
    x |= (SR | modeBits) << 6;
    SPUW_RAW(y + 5, x);
    wait_for_register();
}
