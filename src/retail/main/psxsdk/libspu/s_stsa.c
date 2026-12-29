//! PSYQ=3.5
//! GUIDE: PSYQ=4.0
//! SAMPLER: PSYQ=3.3
#include "libspu_private.h"

unsigned long SpuSetTransferStartAddr(unsigned long addr) {
#ifdef VERSION_SAMPLER
    // This library returns the request, even when the register uses a rounded address.
    _spu_tsa = _spu_FsetRXXa(-1, addr);
    return addr;
#elif defined(RETAIL_GUIDE) // the newer library returns the rounded address
    unsigned _addr;
    _addr = addr;
    if (_addr - 0x1010 > 0x7EFE8) {
        return 0;
    }
    _addr = _spu_FsetRXXa(-1, _addr);
    _spu_tsa = (u16)_addr;
    return (u16)_addr << _spu_mem_mode_plus;
#else
    if (addr < 0x1010 || addr > 0x7FFF8) {
        return 0;
    }
    _spu_tsa = _spu_FsetRXXa(-1, addr);
    return _spu_tsa;
#endif
}
