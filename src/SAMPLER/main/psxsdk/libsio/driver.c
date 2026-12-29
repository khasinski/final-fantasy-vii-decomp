//! PSYQ=3.3
#include "driver.h"

typedef struct {
    u8 data;
    u8 pad01[3];
    u32 status;
    u16 mode;
    u16 control;
    u16 pad0C;
    u16 baud;
} SioRegisters;

typedef struct SioInterrupt {
    struct SioInterrupt* next;
    void (*handle)(void);
    s32 (*check)(void);
    u32 reserved;
} SioInterrupt;

typedef struct {
    char* name;
    s32 flags;
    s32 blockSize;
    char* description;
    void (*init)(void);
    s32 (*open)(SioFile*);
    s32 (*transfer)(SioFile*, s32);
    void (*close)(SioFile*);
    void (*unused[12])(void);
} SioDriver;

// SioInit registers these callbacks with SysEnqIntRP at priority 3.
volatile SioRegisters* g_SioRegisters = (SioRegisters*)0x1F801050;
SioInterrupt g_SioInterrupt = {NULL, SioHandleInterrupt, SioCheckInterrupt, 0};
volatile u32* g_SioInterruptController = (u32*)0x1F801070;
u32 g_SioUnknown = 0x31;

// Indexed by the number of bytes needed in the receive buffer to trigger an interrupt.
u32 g_SioRxThreshold[9] = {0, 0, 1 << 8, 0, 2 << 8, 0, 0, 0, 3 << 8};
char g_SioBadFunction[] = "siocons bad function";

static void SioNoOp(void) {}

extern char g_SioName[];
extern char g_SioDescription[];

// AddSIO passes this descriptor to AddDrv. Only the first four callbacks do work.
SioDriver g_SioDriver = {
    g_SioName, 3, 1, g_SioDescription, SioInit, SioOpen, SioTransfer, SioClose,
    {SioNoOp, SioNoOp, SioNoOp, SioNoOp, SioNoOp, SioNoOp,
     SioNoOp, SioNoOp, SioNoOp, SioNoOp, SioNoOp, SioNoOp},
};
char g_SioName[] = "sio";
char g_SioDescription[] = "SIO console";
char g_SioDeleteName[8] = "sio"; // DelSIO passes a separate copy to DelDrv.
