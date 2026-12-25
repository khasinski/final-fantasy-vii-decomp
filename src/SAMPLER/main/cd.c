//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include <game.h>
#include <libcd.h>
#include <libpress.h>

#include "main/cd.h"

#define CD_MAX_POLLS 65
#define LZS_CHUNK_SECTORS 8

static s32 ReadDiskNo(void);

static s32 s_LzsSector;
static s32 s_LzsSize; // not used
static u8 s_CdBuffer[LZS_CHUNK_SECTORS * 2048];
static u8 s_CdWork[212]; // not used

void SysCdromInit(void) {
    while (!CdInit()) {
    }
    while (!CdReset(0)) {
    }
    CdSetDebug(0);
    DecDCTReset(0);
    g_CdRequest.op = CDOP_IDLE;
    g_CdRequest.frameVSyncs = 1;
}

void SysCdromSetFrameVSyncs(s32 vsyncs) {
    if (vsyncs == 0) {
        vsyncs = 1;
    }
    g_CdRequest.frameVSyncs = vsyncs;
}

// Returns 1 when another request is in progress
inline s32 SysCdromStartRequest(s32 op, s32 sector, size_t size, void* dst, void (*cb)(void)) {
    if (g_CdRequest.op) {
        return 1;
    }
    CdIntToPos(sector, &g_CdRequest.loc);
    g_CdRequest.sectors = (size + 2047) / 2048;
    g_CdRequest.dst = dst;
    g_CdRequest.callback = cb;
    g_CdRequest.op = op;
    return 0;
}

s32 SysCdromStartSeek(s32 sector, void (*cb)(void)) { return SysCdromStartRequest(CDOP_SEEK, sector, 0, NULL, cb); }

s32 SystemLoadFileBySector(s32 sector, s32 size, void* dst, void (*cb)(void)) {
    return SysCdromStartRequest(CDOP_READ_SEEK, sector, size, dst, cb);
}

s32 SysCdromStartLoadLzs(s32 sector, s32 size, void* dst, void (*cb)(void)) {
    if (SysCdromStartRequest(CDOP_LZS_SEEK, sector, size, dst, cb)) {
        return 1;
    }
    s_LzsSector = sector;
    SysCdromSetLzsExtract(s_CdBuffer, dst);
    return 0;
}

// This and the next two are unused in the original.
// @bug in all three: CdControlB returns 1 for success, so the command repeats until it fails
void SysCdromPause(void) {
    if (g_CdRequest.op) {
        while (CdControlB(CdlPause, NULL, NULL)) {
        }
        g_CdRequest.op = CDOP_IDLE;
    }
}

void SysCdromStop(void) {
    if (g_CdRequest.op) {
        while (CdControlB(CdlStop, NULL, NULL)) {
        }
        g_CdRequest.op = CDOP_STOPPED;
    }
}

void SysCdromRecover(void) {
    if (g_CdRequest.op == CDOP_STOPPED) {
        while (CdControlB(CdlStandby, NULL, NULL)) {
        }
        g_CdRequest.op = CDOP_IDLE;
        g_CdRequest.disc = ReadDiskNo();
    }
}

// For DISKINFO.CNF (DISK0001, where [7] is '1').
// @bug nothing reads that file here: the buffer has the last chunk of an LZS file
static s32 ReadDiskNo(void) { return s_CdBuffer[7] - '0'; }

s32 SYS_GetDiskNo(void) { return g_CdRequest.disc; } // unused in the original

// Not called: SystemCdromReadChain ends with its own copy, which does not compile the same as an inline call
static s32 CdRunCallback(void) {
    CdRequest* request = &g_CdRequest;

    if (request->op == CDOP_CALLBACK) {
        request->op = CDOP_IDLE;
        if (g_CdRequest.callback) {
            g_CdRequest.callback();
        }
    }
    return g_CdRequest.op;
}

// Goes one step further with the request; call it until it returns CDOP_IDLE.
// @bug polls is local, so it is not kept between the calls and has no value in the wait steps
s32 SystemCdromReadChain(void) {
    s32 polls;
    s32 status;
    u32 sectors;
    CdRequest* request;
    CdRequest* current;

    switch (g_CdRequest.op) {
    case CDOP_SEEK:
        polls = 0;
        g_CdRequest.op = CDOP_SEEK_WAIT;
        CdControlF(CdlSetloc, (u_char*)&g_CdRequest.loc);
    case CDOP_SEEK_WAIT:
        status = CdSync(1, NULL);
        if (status != CdlComplete) {
            if (status == CdlDiskError || ++polls == CD_MAX_POLLS) {
                g_CdRequest.op = CDOP_SEEK;
            }
        } else {
            g_CdRequest.op = CDOP_CALLBACK;
        }
        break;
    case CDOP_READ_SEEK:
        polls = 0;
        g_CdRequest.op = CDOP_READ_SEEK_WAIT;
        CdControlF(CdlSetloc, (u_char*)&g_CdRequest.loc);
    case CDOP_READ_SEEK_WAIT:
        status = CdSync(1, NULL);
        switch (status) {
        case CdlDiskError:
            g_CdRequest.op = CDOP_READ_SEEK;
            break;
        case CdlComplete:
            g_CdRequest.op = CDOP_READ;
            break;
        default:
            if (++polls == CD_MAX_POLLS) {
                g_CdRequest.op = CDOP_READ_SEEK;
            }
            break;
        }
        break;
    case CDOP_READ:
        g_CdRequest.op = CDOP_READ_WAIT;
        CdRead(g_CdRequest.sectors, g_CdRequest.dst, CdlModeSpeed);
        break;
    case CDOP_READ_WAIT:
        status = CdReadSync(1, NULL);
        if (status != -1) {
            if (status == 0) {
                g_CdRequest.op = CDOP_CALLBACK;
            }
        } else {
            g_CdRequest.op = CDOP_READ_SEEK;
        }
        break;
    case CDOP_LZS_SEEK:
        polls = 0;
        g_CdRequest.op = CDOP_LZS_SEEK_WAIT;
        CdControlF(CdlSetloc, (u_char*)&g_CdRequest.loc);
    case CDOP_LZS_SEEK_WAIT:
        status = CdSync(1, NULL);
        switch (status) {
        case CdlDiskError:
            g_CdRequest.op = CDOP_LZS_SEEK;
            break;
        case CdlComplete:
            g_CdRequest.op = CDOP_LZS_READ;
            break;
        default:
            if (++polls == CD_MAX_POLLS) {
                g_CdRequest.op = CDOP_LZS_SEEK;
            }
            break;
        }
        break;
    case CDOP_LZS_READ:
        sectors = g_CdRequest.sectors;
        g_CdRequest.op = CDOP_LZS_READ_WAIT;
        if (sectors >= LZS_CHUNK_SECTORS) {
            sectors = LZS_CHUNK_SECTORS;
        }
        CdRead(sectors, (u_long*)s_CdBuffer, CdlModeSpeed);
    case CDOP_LZS_READ_WAIT:
        status = CdReadSync(1, NULL);
        if (status != -1) {
            if (status == 0) {
                request = &g_CdRequest;
                g_LzsSrc = s_CdBuffer;
                g_CdRequest.sectors -= LZS_CHUNK_SECTORS;
                s_LzsSector += LZS_CHUNK_SECTORS;
                if (SysCdromContinueLzsExtract() == 0) {
                    request->op = CDOP_CALLBACK;
                } else {
                    CdIntToPos(s_LzsSector, &request->loc);
                    request->op = CDOP_LZS_SEEK;
                }
            }
        } else {
            CdIntToPos(s_LzsSector, &g_CdRequest.loc);
            g_CdRequest.op = CDOP_LZS_SEEK;
        }
        break;
    case CDOP_MOVIE_PLAY:
        CdOpMoviePlay();
        break;
    case CDOP_MOVIE_BUFFER:
        CdOpMovieBuffer();
        break;
    }
    current = &g_CdRequest;
    if (current->op == CDOP_CALLBACK) {
        current->op = CDOP_IDLE;
        if (g_CdRequest.callback) {
            g_CdRequest.callback();
        }
    }
    return g_CdRequest.op;
}

// Haruhiko Okumura's PD implementation modified to work on byte streams.
// Original macros:
#define N 4096      // Size of ring buffer
#define F 18        // Upper limit for match_length
#define THRESHOLD 2 // Encode string into position and length if match_length is greater than this

void SystemLzsDecompress(u8* src, u8* dst) {
    s32 flags, flagCount, i, j;
    u8 *copy, *copyEnd, *dstStart, *srcEnd;

    flagCount = 0;
    dstStart = dst;
    srcEnd = src + *(u32*)src + 3; // @bug one too low: a literal in the last byte is lost
    src += 4;
    for (;;) {
        if (!flagCount) {
            flagCount = 8;
            if (src >= srcEnd) {
                return;
            }
            flags = *src++;
        }
        if (flags & 1) {
            if (src >= srcEnd) {
                return;
            }
            *dst++ = *src++;
        } else {
            if (src >= srcEnd) {
                return;
            }
            i = *src++;
            j = *src++;
            i |= (j & 0xF0) << 4;
            copyEnd = dst + (j & 0x0F) + THRESHOLD + 1;
            copy = &dst[-((dst - dstStart - (i - (N - F))) & (N - 1))];
            for (; copy < dstStart; copy++) {
                *dst++ = 0;
            }
            for (; dst < copyEnd; copy++) {
                *dst++ = *copy;
            }
        }
        flags >>= 1;
        flagCount--;
    }
}

#undef N
#undef F
#undef THRESHOLD
