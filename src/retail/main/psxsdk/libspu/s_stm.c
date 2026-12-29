//! PSYQ=3.5
//! GUIDE: PSYQ=4.0 CC1=2.6.3 O=1 G=8 COMM=true
#include "libspu_private.h"

long SpuSetTransferMode(long mode) {
    s32 transMode;

    switch (mode) {
    case SPU_TRANSFER_BY_DMA:
        transMode = 0;
        break;
    case SPU_TRANSFER_BY_IO:
        transMode = 1;
        break;
    default:
        transMode = 0;
    }
    _spu_trans_mode = mode;
    _spu_transMode = transMode;
    return transMode;
}
