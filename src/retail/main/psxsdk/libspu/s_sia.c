//! PSYQ=3.5
#include "libspu_private.h"

u_long SpuSetIRQAddr(u_long addr) {
    if (addr > 0x7FFF8) {
        return 0;
    } else {
        return _spu_FsetRXXa(0xD2, addr);
    }
}
