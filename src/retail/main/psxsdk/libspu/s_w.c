//! PSYQ=3.5
//! SAMPLER: PSYQ=3.3
#include "libspu_private.h"

u_long SpuWrite(u_char* addr, u_long size) {
    if (size > SPU_MAX_TRANSFER) {
        size = SPU_MAX_TRANSFER;
    }
    _spu_write(addr, size);
    if (_spu_transferCallback == NULL) {
        _spu_inTransfer = 0;
    }
    return size;
}
