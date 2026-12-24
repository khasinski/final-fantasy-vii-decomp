//! PSYQ=3.5
#include "libspu_private.h"

void SpuSetVoiceLoopStartAddr(s32 vNum, u_long lsa) {
    _spu_FsetRXXa(vNum * 8 + 7, lsa);
    wait_for_register();
}
