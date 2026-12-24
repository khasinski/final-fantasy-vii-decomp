//! PSYQ=3.5
#include "libspu_private.h"

void SpuSetVoiceStartAddr(s32 vNum, u_long startAddr) {
    _spu_FsetRXXa(vNum * 8 + 3, startAddr);
    wait_for_register();
}
