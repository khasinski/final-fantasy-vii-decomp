//! PSYQ=4.0 COMM=true
#include "libsnd_private.h"
#include <libetc.h>

void SsInit(void) {
    ResetCallback();
    SpuInit();
    _SsInit();
}
