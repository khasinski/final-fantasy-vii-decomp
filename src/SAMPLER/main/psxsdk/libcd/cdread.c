//! PSYQ=3.3 CC1=2.6.3
#include "common.h"
#include <libcd.h>
#include <libetc.h>

#define READ_TIMEOUT 1200 // vertical blanks

// State of CdRead.
typedef struct {
    CdlCB callback;
    s32 pad0;
    s32 pad1;
    u_long* buf;
    s32 pad2;
    s32 sectorWords;
    s32 left;     // sectors to read, -1 after an error
    s32 lastTime; // of the last sector
    s32 startTime;
    s32 pos; // sector expected next
    CdlCB oldSyncCallback;
    CdlCB oldReadyCallback;
} CdReadState;

extern volatile CdReadState LIBCD_CDREAD_state;

s32 puts(char* s);
s32 cd_read_retry(s32 n);

// Ready callback of CdRead: checks the position of the sector, copies it and ends or retries the read.
void cb_read(u_char intr, u_char* result) {
    CdlLOC head[4];
    CdlCB callback;

    if (intr == CdlDataReady) {
        if (LIBCD_CDREAD_state.left > 0) {
            if (LIBCD_CDREAD_state.sectorWords == 2048 / 4) {
                CdGetSector(head, 3);
                if (CdPosToInt(head) != LIBCD_CDREAD_state.pos) {
                    puts("CdRead: sector error\n");
                    LIBCD_CDREAD_state.left = -1;
                }
            }
            CdGetSector(LIBCD_CDREAD_state.buf, LIBCD_CDREAD_state.sectorWords);
            LIBCD_CDREAD_state.buf += LIBCD_CDREAD_state.sectorWords;
            LIBCD_CDREAD_state.left--;
            LIBCD_CDREAD_state.pos++;
        }
    } else {
        LIBCD_CDREAD_state.left = -1;
    }
    LIBCD_CDREAD_state.lastTime = VSync(-1);
    if (LIBCD_CDREAD_state.left < 0) {
        cd_read_retry(1);
    }
    if (VSync(-1) > LIBCD_CDREAD_state.startTime + READ_TIMEOUT) {
        LIBCD_CDREAD_state.left = -1;
    }
    if (LIBCD_CDREAD_state.left == 0 || VSync(-1) > LIBCD_CDREAD_state.startTime + READ_TIMEOUT) {
        CdSyncCallback(LIBCD_CDREAD_state.oldSyncCallback);
        CdReadyCallback(LIBCD_CDREAD_state.oldReadyCallback);
        CdControl(CdlPause, NULL, NULL);
        callback = LIBCD_CDREAD_state.callback;
        if (callback) {
            callback(LIBCD_CDREAD_state.left == 0 ? CdlComplete : CdlDiskError, result);
        }
    }
}
