//! PSYQ=3.3
#include "common.h"
#include "psxsdk/types.h"
#include <libapi.h>
#include <libetc.h>

static int pad_buf;

#ifdef VERSION_SAMPLER // the older library returns the result of the BIOS
int PadInit(int mode) {
    int ret;

    PadIdentifier = mode;
    pad_buf = -1;
    ResetCallback();
    ret = PAD_init(0x20000001, &pad_buf);
    ChangeClearPAD(0);
    return ret;
}
#else
void PadInit(int mode) {
    PadIdentifier = mode;
    pad_buf = -1;
    ResetCallback();
    PAD_init(0x20000001, &pad_buf);
    ChangeClearPAD(0);
}
#endif

u_long PadRead(int id) {
    PAD_dr(id);
    return ~pad_buf;
}

void PadStop(void) { StopPAD(); }
