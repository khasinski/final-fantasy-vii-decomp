//! PSYQ=3.5
//! GUIDE: PSYQ=4.0
//! SAMPLER: PSYQ=3.3 CC1=2.7.2
#include "libspu_private.h"

#ifdef VERSION_SAMPLER // the older library has no queue for the time that the SPU is off
// Sets (on_off = 1) or clears (on_off = 0) voice bits in a pair of registers and returns the bits.
u_long _SpuSetAnyVoice(long on_off, u_long voice_bit, int lo_reg, int hi_reg) {
    u_long voices = ((SPUR_RAW(hi_reg) & 0xFF) << 16) | SPUR_RAW(lo_reg);

    switch (on_off) {
    case 1:
        voices |= voice_bit & 0xFFFFFF;
        SPUR_RAW(lo_reg) |= voice_bit;
        SPUR_RAW(hi_reg) |= (voice_bit >> 16) & 0xFF;
        break;
    case 0:
        voices &= ~(voice_bit & 0xFFFFFF);
        SPUR_RAW(lo_reg) &= ~voice_bit;
        SPUR_RAW(hi_reg) &= ~((voice_bit >> 16) & 0xFF);
        break;
    }
    return voices & 0xFFFFFF;
}
#else
u_long _SpuSetAnyVoice(long on_off, u_long voice_bit, int lo_reg, int hi_reg) {
    u_long ret;

    if (_spu_env & 1) {
        ret = ((_spu_RQ[hi_reg - 0xC4] & 0xFF) << 16) | _spu_RQ[lo_reg - 0xC4];
    } else {
        ret = ((SPUR_RAW(hi_reg) & 0xFF) << 16) | SPUR_RAW(lo_reg);
    }

    switch (on_off) {
    case 1:
        if (_spu_env & 1) {
            _spu_RQ[lo_reg - 0xC4] |= voice_bit;
            _spu_RQ[hi_reg - 0xC4] |= (voice_bit >> 16) & 0xFF;
            _spu_RQmask |= on_off << ((lo_reg - 0xC6) >> 1);
        } else {
            SPUW_RAW(lo_reg, SPUR_RAW(lo_reg) | voice_bit);
            SPUW_RAW(hi_reg, SPUR_RAW(hi_reg) | ((voice_bit >> 16) & 0xFF));
        }
        ret |= voice_bit & 0xFFFFFF;
        break;
    case 0:
        if (_spu_env & 1) {
            _spu_RQ[lo_reg - 0xC4] &= ~voice_bit;
            _spu_RQ[hi_reg - 0xC4] &= ~((voice_bit >> 16) & 0xFF);
            _spu_RQmask |= 1 << ((lo_reg - 0xC6) >> 1);
        } else {
            SPUW_RAW(lo_reg, SPUR_RAW(lo_reg) & ~voice_bit);
            SPUW_RAW(hi_reg, SPUR_RAW(hi_reg) & ~((voice_bit >> 16) & 0xFF));
        }
        ret &= ~(voice_bit & 0xFFFFFF);
        break;
    }
    return ret & 0xFFFFFF;
}
#endif
