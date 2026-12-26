//! PSYQ=3.3
#include "../../../../retail/main/psxsdk/libspu/libspu_private.h"
#include <libapi.h>

long SpuIsTransferCompleted(long flag) {
    long result;
    if (_spu_trans_mode == SPU_TRANSFER_BY_IO || _spu_inTransfer == 1) {
        return 1;
    }
    result = TestEvent(_spu_EVdma);
    if (flag == SPU_TRANSFER_WAIT) {
        while (!result) {
            result = TestEvent(_spu_EVdma);
        }
        _spu_inTransfer = result = 1;
    } else if (result == 1) {
        _spu_inTransfer = result;
    }
    return result;
}
