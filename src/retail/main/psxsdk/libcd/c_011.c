//! PSYQ=3.3
#include "libcd_private.h"
#include "cd_registers.h"

#define DMA_BUSY 0x01000000
#define DMA_CDROM 3
#define DMA_START 0x11000000     // the processor waits
#define DMA_START_CHOP 0x11400100 // the processor runs between the blocks

// Halfwords of a StHEADER
enum { HEAD_ID, HEAD_CHANNEL, HEAD_SECTOR, HEAD_SECTORS, HEAD_FRAME };

typedef struct {
    u_long* madr;
    u_long bcr;
    u_long chcr;
    u_long unused;
} DmaChannel;

#define DMA_CHANNELS ((volatile DmaChannel*)0x1F801080)

static volatile u_long* dev5_delay = (u_long*)0x1F801018;
static volatile u_long* common_delay = (u_long*)0x1F801020;
static volatile u_long* dma_pcr = (u_long*)0x1F8010F0;
static volatile u_long* dma_icr = (u_long*)0x1F8010F4;
static volatile u_long* dma_chcr1 = (u_long*)0x1F801098;
static volatile u_long* dma_madr1 = (u_long*)0x1F801090;
static volatile u_long* dma_chcr2 = (u_long*)0x1F8010A8;
static volatile u_long* dma_madr2 = (u_long*)0x1F8010A0;
static volatile u_long* dma_chcr3 = (u_long*)0x1F8010B8;
static volatile u_long* dma_madr3 = (u_long*)0x1F8010B0;
static volatile u_long* dma_chcr5 = (u_long*)0x1F8010D8;
static volatile u_long* dma_madr5 = (u_long*)0x1F8010D0;
static volatile u_long* i_reg = (u_long*)0x1F801070;
static volatile u_long* i_mask = (u_long*)0x1F801074;
static s32 debug_cause = 0; // why the last interrupt ended

void mem2mem(u_long* dst, u_long* src, u32 num, u32 last);
void dma_execute(s32 channel, void* address, u32 blocks, u32 words, u32 control, u_char interrupt, u32 unused);

// A sector of the stream has arrived: put its header and its data into the ring.
void StCdInterrupt(void) {
    static volatile u_short* header;
    volatile s16 status[4];
    CdlLOC loc;
    u_char result[8];
    u_long* src;
    u_long* dst;
    u_char* p;
    u32 control;
    u32 i;

    if (StFinalSector == 1) {
        return;
    }
    if (StRgb24 != 0 && (*dma_chcr1 & DMA_BUSY)) {
        StCdIntrFlag = 1;
        if (StEmu_Addr != 0) {
            StEmu_Idx++;
        }
        debug_cause = 1;
        return;
    }
    if (CdReady(1, result) == CdlDiskError) {
        return;
    }
    status[1] = result[0];
    status[2] = result[1];
    if (status[1] & CdlStatSeekError) {
        debug_cause = 3;
        return;
    }
    header = (u_short*)&StRingAddr[StRingIdx1];
    if (header[HEAD_ID] != RING_FREE) {
        if (StEmu_Addr != 0) {
            StEmu_Idx++;
        }
        debug_cause = 4;
        return;
    }
    *cd_index = 0;
    *cd_request = 0;
    *cd_index = 0;
    *cd_request = 0x80;
    *dev5_delay = 0x20943;
    *common_delay = 0x1323;
    if (StMode == 0) {
        p = (u_char*)&loc;
        do {
            *p++ = *cd_data;
        } while (p < (u_char*)(&loc + 1));
        for (i = 0; i < 8; i++) {
            *cd_data;
        }
    }
    control = DMA_START;
    if (StEmu_Addr != 0) {
        mem2mem((u_long*)header, (u_long*)(StEmu_Addr + (StEmu_Idx << 11)), sizeof(StHEADER) / 4, 0);
    } else {
        dma_execute(DMA_CDROM, (void*)header, 0, sizeof(StHEADER) / 4, control, 0, 0);
    }
    while (*dma_chcr3 & DMA_BUSY) {
    }
    ((StHEADER*)header)->loc = loc;
    *dev5_delay = 0x20843;
    *common_delay = 0x1325;
    if (StSTART_FLAG == 1 && StStartFrame != 0) {
        if (StStartFrame != header[HEAD_FRAME]) {
            header[HEAD_ID] = RING_FREE;
            if (StEmu_Addr != 0) {
                StEmu_Idx++;
            }
            return;
        }
        StSTART_FLAG = 0;
    }
    if (header[HEAD_ID] != 0x160 || ((header[HEAD_CHANNEL] >> 10) & 0x1F) != CChannel) {
        if (StEmu_Addr != 0) {
            StEmu_Idx = 0;
        } else {
            header[HEAD_ID];
        }
        debug_cause = 5;
        header[HEAD_ID] = RING_FREE;
        return;
    }
    if (Stsector_offset != header[HEAD_SECTOR] || (Stframe_no != 0 && Stframe_no != header[HEAD_FRAME])) {
        Stframe_no = 0;
        Stsector_offset = 0;
        init_ring_status(StRingIdx2, StRingIdx1 - StRingIdx2);
        StRingIdx1 = StRingIdx2;
        header[HEAD_ID] = RING_FREE;
        if (StEmu_Addr != 0) {
            StEmu_Idx++;
        }
        debug_cause = 6;
        return;
    }
    if (header[HEAD_SECTOR] == 0) {
        Stsector_offset = 0;
        Stframe_no = header[HEAD_FRAME];
        if (StEndFrame != 0 && (u32)Stframe_no >= StEndFrame) {
            Stframe_no = 0;
            Stsector_offset = 0;
            init_ring_status(StRingIdx2, StRingIdx1 - StRingIdx2);
            StRingIdx1 = StRingIdx2;
            header[HEAD_ID] = RING_FREE;
            StSTART_FLAG = 1;
            if (StFunc2 != NULL) {
                StFunc2();
            }
            if (StEmu_Addr != 0) {
                StEmu_Idx++;
            }
            debug_cause = 7;
            return;
        }
        if ((u32)(StRingSize - StRingIdx1 - 1) < header[HEAD_SECTORS]) {
            // The frame does not fit behind the last one, it goes to the start of the ring.
            if (StEndFrame == 0) {
                header[HEAD_ID] = RING_END;
                StSTART_FLAG = 1;
                if (StFunc2 != NULL) {
                    StFunc2();
                }
                if (StEmu_Addr != 0) {
                    StEmu_Idx++;
                }
                debug_cause = 8;
                return;
            }
            if ((s16)StRingAddr->id != RING_FREE) {
                header[HEAD_ID] = RING_FREE;
                if (StEmu_Addr != 0) {
                    StEmu_Idx++;
                }
                debug_cause = 9;
                return;
            }
            header[HEAD_ID] = RING_END;
            dst = (u_long*)StRingAddr;
            src = (u_long*)header;
            StRingIdx1 = 0;
            for (i = 0; i < sizeof(StHEADER) / 4; i++) {
                *dst++ = *src++;
            }
            header = (u_short*)StRingAddr;
        }
        StRingIdx2 = StRingIdx1;
    }
    debug_cause = 10;
    Stsector_offset++;
    StRingBase = (u_long*)&StRingAddr[StRingSize] + StRingIdx1 * SECTOR_WORDS;

    if (StRgb24 != 0) {
        control = DMA_START;
        *dev5_delay = 0x20943;
        *common_delay = 0x1323;
    } else {
        *dev5_delay = 0x21020843;
        control = DMA_START_CHOP;
    }
    if (header[HEAD_SECTORS] - 1 == header[HEAD_SECTOR]) {
        StFinalSector = 1;
        if (StEmu_Addr != 0) {
            mem2mem(StRingBase, (u_long*)(StEmu_Addr + (StEmu_Idx << 11) + sizeof(StHEADER)), SECTOR_WORDS, 1);
            StEmu_Idx++;
        } else {
            dma_execute(DMA_CDROM, StRingBase, 0, SECTOR_WORDS, control, 1, 0);
        }
        Stsector_offset = 0;
        Stframe_no = 0;
        CChannel = StCHANNEL;
    } else {
        if (StEmu_Addr != 0) {
            mem2mem(StRingBase, (u_long*)(StEmu_Addr + (StEmu_Idx << 11) + sizeof(StHEADER)), SECTOR_WORDS, 0);
            StEmu_Idx++;
        } else {
            dma_execute(DMA_CDROM, StRingBase, 0, SECTOR_WORDS, control, 0, 0);
        }
    }
    *common_delay = 0x1325;
    header[HEAD_ID] = RING_FILLED;
    StRingIdx1++;
    if (StEmu_Addr != 0 && StFinalSector != 0) {
        data_ready_callback();
    }
}

void mem2mem(u_long* dst, u_long* src, u32 num, u32 last) {
    u32 i;

    for (i = 0; i < num; i++) {
        *dst++ = *src++;
    }
}

// Read a register after a write to be sure that the write has arrived.
#define READ_BACK(reg) \
    do {               \
        last = (reg);  \
    } while (0)

// Start the DMA of a channel. `interrupt`: ask for an interrupt at its end.
void dma_execute(s32 channel, void* address, u32 blocks, u32 words, u32 control, u_char interrupt, u32 unused) {
    s32 i;
    s32 enable;
    s32 value;
    u_char mask;
    volatile s32 last;
    volatile s32* reg;

    for (i = 0; DMA_CHANNELS[channel].chcr & DMA_BUSY; i++) {
        if (i == 0x10000) {
            printf("DMA STATUS ERROR %x\n", DMA_CHANNELS[channel].chcr);
            break;
        }
    }
    if (interrupt == 1) {
        mask = ((u_char*)dma_icr)[2];
        mask |= 1 << channel;
        ((u_char*)dma_icr)[2] = mask;
    } else {
        mask = ((u_char*)dma_icr)[2];
        mask &= ~(1 << channel);
        ((u_char*)dma_icr)[2] = mask;
    }
    READ_BACK(*dma_icr);
    value = channel << 2;
    value = value + 3;
    enable = 1;
    enable = enable << value;
    reg = (volatile s32*)&DMA_CHANNELS[channel].madr;
    value = *dma_pcr;
    value |= enable;
    *dma_pcr = value;
    *reg++ = (s32)address;
    *reg++ = (blocks << 16) | words;
    while (!(*cd_index & 0x40)) {
    }
    *reg = control;
    READ_BACK(*reg);
}
