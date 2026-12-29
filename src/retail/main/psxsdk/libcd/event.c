//! PSYQ=3.5
//! GUIDE: PSYQ=4.0 CC1=2.6.3
#include "libcd_private.h"
#include <kernel.h>

int CdInit(void) {
    int i = 4;

    while (CdReset(1) != 1) {
        if (!i--) {
            printf("CdInit: Init failed\n");
            return 0;
        }
    }

    CdSyncCallback(def_cbsync);
    CdReadyCallback(def_cbready);
    CdReadCallback(def_cbread);
    return 1;
}

void def_cbsync(u_char intr, u_char* result) {
    DeliverEvent(HwCdRom, EvSpCOMP);
}

void def_cbready(u_char intr, u_char* result) {
    DeliverEvent(HwCdRom, EvSpDR);
}

void def_cbread(u_char intr, u_char* result) {
    DeliverEvent(HwCdRom, EvSpDR);
}
