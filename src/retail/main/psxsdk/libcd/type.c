//! PSYQ=3.5
#include "libcd_private.h"

#include <libetc.h>

int CdDiskReady(int mode) {
    u_char result[8];
    int ret;
    int i;

    CdControlB(CdlNop, NULL, result);
    if (result[0] & CdlStatShellOpen)
        return CdlStatShellOpen;

    ret = CdControlB(CdlGetTN, NULL, result);
    if (mode == 1) {
        if (result[0] == CdlStatStandby && ret != 0)
            return CdlComplete;
        return CdlDiskError;
    }

    for (i = 0; i < 10; i++) {
        if (result[0] & CdlStatStandby) {
            if (result[0] == CdlStatStandby && ret != 0)
                return CdlComplete;
            do {
                VSync(30);
                ret = CdControlB(CdlGetTN, NULL, result);
            } while (result[0] != CdlStatStandby || ret == 0);
            return CdlComplete;
        }
        VSync(30);
        ret = CdControlB(CdlGetTN, NULL, result);
    }
    return CdlDiskError;
}

int CdGetDiskType(void) {
    CdlLOC pos;
    u_char buf[2048];
    u_char result[8];
    u_char mode = CdlModeSpeed;
    int i;
    int ready;

    CdControl(CdlNop, NULL, result);
    if (result[0] & CdlStatShellOpen)
        return CdlStatShellOpen;

    CdIntToPos(16, &pos);
    CdControl(CdlSetmode, &mode, NULL);
    CdControl(CdlReadS, (u_char*)&pos, NULL);
    i = 0;
    while ((ready = CdReady(0, result)) != CdlDataReady && ++i < 10) {
        CdControl(CdlReadS, (u_char*)&pos, NULL);
    }
    if (ready != CdlDataReady) {
        if (result[0] & CdlStatShellOpen)
            return CdlStatShellOpen;
        if (result[0] & CdlStatStandby)
            return CdlOtherFormat;
        return CdlStatNoDisk;
    }

    CdControl(CdlPause, NULL, NULL);
    CdGetSector(buf, 0x200);
    if (strncmp((char*)&buf[1], "CD001", 5) != 0)
        return CdlOtherFormat;
    return CdlCdromFormat;
}
