//! PSYQ=3.3 CC1=2.6.3
#include "common.h"
#include "libcd.h"

extern CdlCB LIBCD_CDREAD_CD_cbread;

// Installs the read callback and returns the old one.
CdlCB CdReadCallback(CdlCB func) {
    CdlCB old = LIBCD_CDREAD_CD_cbread;

    LIBCD_CDREAD_CD_cbread = func;
    return old;
}
