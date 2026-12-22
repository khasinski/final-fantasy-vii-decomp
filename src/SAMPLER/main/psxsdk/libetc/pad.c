//! PSYQ=3.3 CC1=2.6.3
#include "common.h"

extern s32 s_PadMode;
extern s32 LIBETC_PAD_pad_buf;

int ResetCallback(void);
s32 PAD_init(s32 type, s32* buf);
void ChangeClearPAD(s32 mode);

s32 PadInit(s32 mode) {
    s32 ret;

    s_PadMode = mode;
    LIBETC_PAD_pad_buf = -1;
    ResetCallback();
    ret = PAD_init(0x20000001, &LIBETC_PAD_pad_buf);
    ChangeClearPAD(0);
    return ret;
}
