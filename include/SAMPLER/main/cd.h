#ifndef MAIN_CD_H
#define MAIN_CD_H

#include <game.h>
#include <libcd.h>

typedef enum {
    CDOP_IDLE,           // nothing in progress
    CDOP_SEEK,           // send Setloc for a request that reads nothing
    CDOP_SEEK_WAIT,      // wait for Setloc, then CALLBACK
    CDOP_READ_SEEK,      // send Setloc for a raw file read
    CDOP_READ_SEEK_WAIT, // wait for Setloc, then READ
    CDOP_READ,           // start CdRead of the whole file
    CDOP_READ_WAIT,      // wait for CdRead, then CALLBACK
    CDOP_STOPPED,        // drive stopped, SysCdromRecover recovers it
    CDOP_MOVIE_PLAY,     // movie is streaming
    CDOP_MOVIE_BUFFER,   // movie stream started, waiting for the first frame
    CDOP_MOVIE_READY,    // movie buffered, waiting for playback to start
    CDOP_LZS_SEEK,       // send Setloc for the next lzs chunk
    CDOP_LZS_SEEK_WAIT,  // wait for Setloc, then LZS_READ
    CDOP_LZS_READ,       // start CdRead of up to 8 sectors
    CDOP_LZS_READ_WAIT,  // wait for CdRead, extract the chunk, then LZS_SEEK or CALLBACK
    CDOP_CALLBACK = 16,  // go IDLE and invoke the user callback
} CdOp;

typedef struct {
    CdOp op;
    s32 frameVSyncs; // set to 1 or more, never read
    s32 disc;
    CdlLOC loc;
    size_t sectors;
    u8 pad[0x10];
    void* dst;
    void (*callback)(void);
} CdRequest;

extern CdRequest g_CdRequest;

// cd.c
void SysCdromInit(void);
void SysCdromSetFrameVSyncs(s32 vsyncs);
s32 SysCdromStartRequest(s32 op, s32 sector, size_t size, void* dst, void (*cb)(void));
s32 SysCdromStartSeek(s32 sector, void (*cb)(void));
s32 SystemLoadFileBySector(s32 sector, s32 size, void* dst, void (*cb)(void));
s32 SysCdromStartLoadLzs(s32 sector, s32 size, void* dst, void (*cb)(void));
void SysCdromPause(void);
void SysCdromStop(void);
void SysCdromRecover(void);
s32 SYS_GetDiskNo(void);
s32 SystemCdromReadChain(void);

// lzss
extern u8* g_LzsSrc; // next compressed byte of the chunk being extracted
s32 SysCdromContinueLzsExtract(void);

// movie.c
s32 SysMoviePlay(u8* buffer, s32 movie);
void CdOpMovieBuffer(void);
s32 SysMovieStartPlay(void);
void CdOpMoviePlay(void);
void SysMovieAbortPlay(void);

#endif
