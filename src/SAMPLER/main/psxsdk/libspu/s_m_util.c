//! PSYQ=3.3 CC1=2.7.2
#include "common.h"

// Sets (on = 1) or clears (on = 0) voice bits in a pair of SPU registers and returns the bits.

extern volatile u16* LIBSPU_SPU__spu_RXX;

s32 _SpuSetAnyVoice(s32 on, u32 bits, s32 lo, s32 hi) {
    u32 voices = ((LIBSPU_SPU__spu_RXX[hi] & 0xFF) << 16) | LIBSPU_SPU__spu_RXX[lo];

    switch (on) {
    case 1:
        voices |= bits & 0xFFFFFF;
        LIBSPU_SPU__spu_RXX[lo] |= bits;
        LIBSPU_SPU__spu_RXX[hi] |= (bits >> 16) & 0xFF;
        break;
    case 0:
        voices &= ~(bits & 0xFFFFFF);
        LIBSPU_SPU__spu_RXX[lo] &= ~bits;
        LIBSPU_SPU__spu_RXX[hi] &= ~((bits >> 16) & 0xFF);
        break;
    }
    return voices & 0xFFFFFF;
}
