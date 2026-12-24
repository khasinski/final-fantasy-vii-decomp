//! PSYQ=3.5
#include "libspu_private.h"

void SpuSetVoicePitch(s32 vNum, u16 pitch) {
    SPUW_RAW(vNum * 8 + 2, pitch);
    wait_for_register();
}
