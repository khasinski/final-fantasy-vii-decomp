//! PSYQ=3.5
//! SAMPLER: PSYQ=3.3
#include "libspu_private.h"

unsigned long SpuSetTransferStartAddr(unsigned long addr) {
#ifdef VERSION_SAMPLER
    // This library returns the request, even when the register uses a rounded address.
    _spu_tsa = _spu_FsetRXXa(-1, addr);
    return addr;
#else
    if (addr < 0x1010 || addr > 0x7FFF8) {
        return 0;
    }
    _spu_tsa = _spu_FsetRXXa(-1, addr);
    return _spu_tsa;
#endif
}
