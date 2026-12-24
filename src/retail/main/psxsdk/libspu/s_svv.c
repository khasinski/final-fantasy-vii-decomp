//! PSYQ=3.5
#include "libspu_private.h"

void SpuSetVoiceVolume(s32 vNum, s16 volL, s16 volR) {
    volL &= 0x7FFF;
    volR &= 0x7FFF;

    SPUW_RAW(vNum * 8 + 0, volL);
    SPUW_RAW(vNum * 8 + 1, volR);
    wait_for_register();
}
