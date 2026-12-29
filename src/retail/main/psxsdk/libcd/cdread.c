//! PSYQ=3.5
//! GUIDE: PSYQ=4.0
//! SAMPLER: PSYQ=3.3
#include "libcd_private.h"
#include <libetc.h>

#define READ_TIMEOUT 1200 // vertical blanks

typedef struct {
    int num_sectors;
    u_long* buf;
    u_long* cur_buf;
    int mode;
    int size;
    int remaining;
    int start_time2;
    int start_time;
    int pos;
    CdlCB sync_callback;
    CdlCB ready_callback;
} CD_READ_ATTR;

static CdlCB CD_cbread = NULL;
static volatile CD_READ_ATTR ReadAttr = {0};

int cd_read_retry(int mode);

void cb_read(u_char intr, u_char* result) {
    u_long buf[3];

    if (intr == CdlDataReady) {
        if (ReadAttr.remaining > 0) {
            if (ReadAttr.size == 0x200) {
                CdGetSector(buf, 3);
                if (CdPosToInt((CdlLOC*)buf) != ReadAttr.pos) {
                    puts("CdRead: sector error\n");
                    ReadAttr.remaining = -1;
                }
            }
            CdGetSector(ReadAttr.cur_buf, ReadAttr.size);
            ReadAttr.cur_buf += ReadAttr.size;
            ReadAttr.remaining--;
            ReadAttr.pos++;
        }
    } else {
        ReadAttr.remaining = -1;
    }

    ReadAttr.start_time2 = VSync(-1);
    if (ReadAttr.remaining < 0) {
        cd_read_retry(1);
    }
    if (VSync(-1) > ReadAttr.start_time + READ_TIMEOUT) {
        ReadAttr.remaining = -1;
    }
    if (ReadAttr.remaining == 0 || VSync(-1) > ReadAttr.start_time + READ_TIMEOUT) {
        CdSyncCallback(ReadAttr.sync_callback);
        CdReadyCallback(ReadAttr.ready_callback);
        CdControl(CdlPause, NULL, NULL);
        if (CD_cbread) {
            CD_cbread(
                ReadAttr.remaining == 0 ? CdlComplete : CdlDiskError, result);
        }
    }
}

int cd_read_retry(int mode) {
    u_char param;

    CdSyncCallback(0);
    CdReadyCallback(0);
    if (CdStatus() & CdlStatShellOpen) {
        if ((VSync(-1) & 0x3f) == 0) {
            puts("CdRead: Shell open...\n");
        }
        CdControlF(CdlNop, NULL);
        ReadAttr.start_time = VSync(-1);
        ReadAttr.remaining = -1;
        return ReadAttr.remaining;
    }
    if (mode) {
        puts("CdRead: retry...\n");
        CdControl(CdlPause, NULL, NULL);
        if (CdControl(CdlSetloc, (u_char*)CdLastPos(), NULL) == 0) {
            return ReadAttr.remaining = -1;
        }
    }
    CdFlush();
    if ((param = ReadAttr.mode) != CdMode() || mode) {
        if (CdControl(CdlSetmode, &param, NULL) == 0) {
            ReadAttr.remaining = -1;
            return ReadAttr.remaining;
        }
    }
    ReadAttr.pos = CdPosToInt(CdLastPos());
    CdReadyCallback(cb_read);
    ReadAttr.cur_buf = ReadAttr.buf;
    CdControlF(CdlReadN, NULL);
    ReadAttr.remaining = ReadAttr.num_sectors;
    ReadAttr.start_time2 = VSync(-1);
    return ReadAttr.remaining;
}

#ifndef VERSION_SAMPLER // added after the library of the sampler
void CdReadBreak(void) {
    ReadAttr.remaining = 0;
    CdSyncCallback(ReadAttr.sync_callback);
    CdReadyCallback(ReadAttr.ready_callback);
    CdControl(CdlPause, NULL, NULL);
}
#endif

int CdRead(int sectors, u_long* buf, int mode) {
    ReadAttr.mode = mode;
    switch (ReadAttr.mode & (CdlModeSize0 | CdlModeSize1)) {
    case 0:
        ReadAttr.size = 0x200;
        break;
    case CdlModeSize1:
        ReadAttr.size = 0x249;
        break;
    default:
        ReadAttr.size = 0x246;
        break;
    }
    ReadAttr.mode |= CdlModeSize1;
    ReadAttr.buf = buf;
    ReadAttr.num_sectors = sectors;
    ReadAttr.sync_callback = CdSyncCallback(NULL);
    ReadAttr.ready_callback = CdReadyCallback(NULL);
    ReadAttr.start_time = VSync(-1);
    if (CdStatus() & (CdlStatPlay | CdlStatSeek | CdlStatRead)) {
        CdControlB(CdlPause, NULL, NULL);
    }
    return cd_read_retry(0) > 0;
}

int CdReadSync(int mode, u_char* result) {
    int ret;

    do {
        if (VSync(-1) > ReadAttr.start_time + READ_TIMEOUT) {
            ret = -1;
        } else if (
            ReadAttr.remaining < 0 || VSync(-1) > ReadAttr.start_time2 + 60) {
            cd_read_retry(1);
            ret = ReadAttr.num_sectors;
        } else {
            ret = ReadAttr.remaining;
        }
    } while (mode == 0 && ret > 0);

    CdReady(1, result);
    return ret;
}

CdlCB CdReadCallback(CdlCB func) {
    CdlCB prev = CD_cbread;
    CD_cbread = func;
    return prev;
}

