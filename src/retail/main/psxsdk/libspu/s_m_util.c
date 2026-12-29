//! PSYQ=3.5
//! GUIDE: PSYQ=4.0 CC1=2.6.3
//! SAMPLER: PSYQ=3.3
#include "libspu_private.h"

int _SpuIsInAllocateArea(unsigned addr) {
    int i;

#ifndef VERSION_SAMPLER
    if (_spu_memList == NULL) {
        return 0;
    }
#endif
    for (i = 0;; i++) {
        if (_spu_memList[i].addr & 0x80000000) {
            continue;
        }
        if (_spu_memList[i].addr & 0x40000000) {
            break;
        }
        if (addr <= (_spu_memList[i].addr & 0x0FFFFFFF)) {
            return 1;
        }
        if (addr < (_spu_memList[i].addr & 0x0FFFFFFF) + _spu_memList[i].size) {
            return 1;
        }
    }
    return 0;
}

int _SpuIsInAllocateArea_(unsigned addr) {
    int i;

    addr <<= _spu_mem_mode_plus;
#ifndef VERSION_SAMPLER
    if (_spu_memList == NULL) {
        return 0;
    }
#endif
    for (i = 0;; i++) {
        if (_spu_memList[i].addr & 0x80000000) {
            continue;
        }
        if (_spu_memList[i].addr & 0x40000000) {
            break;
        }
        if (addr <= (_spu_memList[i].addr & 0x0FFFFFFF)) {
            return 1;
        }
        if (addr < (_spu_memList[i].addr & 0x0FFFFFFF) + _spu_memList[i].size) {
            return 1;
        }
    }
    return 0;
}
