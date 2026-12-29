#ifndef LIBCD_PRIVATE_H
#define LIBCD_PRIVATE_H

#include "common.h"
#include "psxsdk/types.h"
#include <libapi.h>
#include <libc.h>
#include <libcd.h>

#define CdlReset 0x0A

// bios.c: commands and interrupts of the drive
extern CdlCB CD_cbsync;
extern CdlCB CD_cbready;
extern int CD_debug;
extern int CD_nopen; // how often the shell was opened
extern CdlLOC CD_pos;
extern u_char CD_mode;
extern u_char CD_com;
extern char* CD_comstr[];
extern char* CD_intstr[];

int CD_init(void);
void CD_initintr(void);
void CD_flush(void);
int CD_initvol(void);
int CD_sync(int mode, u_char* result);
int CD_ready(int mode, u_char* result);
int CD_cw(u_char com, u_char* param, u_char* result, s32 noWait);
int CD_vol(CdlATV* vol);
int CD_getsector(void* madr, int size);
int CD_datasync(int mode);

// Streaming: cdrom.c, cdread2.c, c_*.c
#define SECTOR_WORDS 504 // data of a sector behind its header

// StHEADER.id of a sector in the ring
#define RING_FREE 0
#define RING_END 1    // the rest of the ring is not used, the next frame is at its start
#define RING_READY 2  // first sector of a complete frame
#define RING_FILLED 3 // sector is in memory
#define RING_LOCKED 4 // given out by StGetNext

extern StHEADER* StRingAddr;
#ifdef RETAIL_GUIDE
#define RING_HEADER(n) ((u_char*)StRingAddr + ((n) << 5)) // a header has 32 bytes
typedef u_short RingId;
#else
#define RING_HEADER(n) (&StRingAddr[n])
typedef volatile u_short RingId;
#endif
extern volatile s32 StRingSize;
extern s32 StRingIdx1; // sector to write
extern s32 StRingIdx2; // start of the frame that is being read
extern s32 StRingIdx3; // next frame for StGetNext
extern u_long* StRingBase;
extern s32 StRgb24;
extern s32 StEmu_Addr;
extern s32 StEmu_Idx;
extern s32 StSTART_FLAG;
extern s32 StStartFrame;
extern s32 StEndFrame;
extern s32 StFinalSector;
extern s32 Stframe_no;
extern s16 Stsector_offset;
extern s32 StCdIntrFlag;
extern s32 StCHANNEL;
extern s32 CChannel;
extern s32 StMode;
extern void (*StFunc1)(void);
extern void (*StFunc2)(void);

int init_ring_status(s32 start, u32 count);
void data_ready_callback(void);
void StCdInterrupt(void);

#endif
