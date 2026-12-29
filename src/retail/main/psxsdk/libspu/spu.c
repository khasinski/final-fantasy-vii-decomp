//! PSYQ=3.5
//! GUIDE: PSYQ=4.0
//! SAMPLER: PSYQ=3.3
#include "libspu_private.h"
#include <libapi.h>
#include <stdarg.h>

#define DMA_READ 1  // SPU to RAM
#define DMA_WRITE 0 // RAM to SPU
#define DMA_CHCR_WRITE 0x01000201
#define DMA_CHCR_READ 0x01000200

// Commands of _spu_t
#define TRANSFER_READ 0
#define TRANSFER_WRITE 1
#define TRANSFER_ADDRESS 2
#define TRANSFER_START 3

#ifdef VERSION_SAMPLER
typedef int DmaCounter;
#define IO_TIMEOUT 5000
static int ioTimer = 0;
u16 _spu_tsa = 0;
#else
typedef unsigned DmaCounter;
#define IO_TIMEOUT DMA_TIMEOUT
#endif
union SpuUnion* _spu_RXX = (union SpuUnion*)0x1F801C00;
static volatile unsigned* dma_spu_madr = (unsigned*)0x1F8010C0;
static volatile unsigned* dma_spu_bcr = (unsigned*)0x1F8010C4;
static volatile unsigned* dma_spu_chcr = (unsigned*)0x1F8010C8;
static volatile unsigned* dma_dpcr = (unsigned*)0x1F8010F0;
static volatile unsigned* spu_delay = (unsigned*)0x1F801014;
#ifndef VERSION_SAMPLER
u16 _spu_tsa = 0;
#endif
int _spu_transMode = 0;
int _spu_addrMode = 0;
int _spu_mem_mode = 2;
int _spu_mem_mode_plus = 3;
int _spu_mem_mode_unit = 8;
int _spu_mem_mode_unitM = 7;
int _spu_inTransfer = 1;
void (*volatile _spu_transferCallback)() = NULL;
void (*volatile _spu_IRQCallback)() = NULL;
static u8 silent_block[16] = {7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7};
static int dma_direction = DMA_WRITE;
static int spu_madr = 0;
static int spu_bcr = 0;

#ifdef VERSION_SAMPLER
static inline void _spu_FsetDelayW(void) {
    *spu_delay = (*spu_delay & 0xF0FFFFFF) | 0x20000000;
}

static inline void _spu_FsetDelayR(void) {
    *spu_delay = (*spu_delay & 0xF0FFFFFF) | 0x22000000;
}

static inline void _spu_FwaitFs(void) {
    volatile int i;
    volatile int product;

    product = 13;
    for (i = 0; i < 240; i++) {
        product *= 3;
    }
}

int _spu_stopTransfer(void) {
    u16 control = SPUR(spucnt);
    SPUW(spucnt, control & ~(SPU_CTRL_MASK_SPU_ENABLE | SPU_CTRL_MASK_SRAM_TRANSFER_MODE));
    _spu_FwaitFs();
    control &= ~SPU_CTRL_MASK_SRAM_TRANSFER_MODE;
    SPUW(spucnt, control);
    return 0;
}

// Older 32-byte initialization record. Its mask bits differ from SpuVoiceAttr.
typedef struct {
    u32 voice;
    u32 mask;
    SpuVolume volume;
    u32 unused0C; // The reset path skips the word between volume and pitch.
    u16 pitch;
    u16 unused12; // Both routines access pitch at 0x10 and the address at 0x14.
    u32 addr;
    u32 loop_addr;
    union {
        u32 value;
        struct {
            u16 second;
            u16 first;
        } regs;
    } adsr;
} InitialVoice;

void _spu_initVoices(InitialVoice* attr);
#endif

int _spu_init(int bHot) {
#ifdef VERSION_SAMPLER
    InitialVoice attr;

    _spu_transMode = 0;
    _spu_addrMode = 0;
    _spu_tsa = 0;
    *dma_dpcr |= DMA_DPCR_SPU_PRIORITY_HIGH | DMA_DPCR_MASK_DMA4_ENABLE;
    SPUW(spucnt, 0);
    _spu_FwaitFs();
    ioTimer = 0;
#else
    unsigned ioTimer;
    int i;

    *dma_dpcr |= DMA_DPCR_SPU_PRIORITY_HIGH | DMA_DPCR_MASK_DMA4_ENABLE;
    SPUW(main_vol.left, 0);
    SPUW(main_vol.right, 0);
    SPUW(spucnt, 0);
    _spu_transMode = 0;
    _spu_addrMode = 0;
    _spu_tsa = 0;
    _spu_FwaitFs();
    SPUW(main_vol.left, 0);
    SPUW(main_vol.right, 0);

    ioTimer = 0;
#endif
    while (SPUR(spustat) & 0x7FF) {
        if (++ioTimer > IO_TIMEOUT) {
            printf("SPU:T/O [%s]\n", "wait (reset)");
            break;
        }
    }

    _spu_mem_mode = 2;
    _spu_mem_mode_plus = 3;
    _spu_mem_mode_unit = 8;
    _spu_mem_mode_unitM = 7;
    SPUW(data_trans, 4);
#ifdef VERSION_SAMPLER
    SPUW(main_vol.left, 0);
    SPUW(main_vol.right, 0);
#endif
    SPUW(rev_vol.left, 0);
    SPUW(rev_vol.right, 0);
    SPUW(key_off[0], 0xFFFF);
    SPUW(key_off[1], 0xFFFF);
    SPUW(rev_mode[0], 0);
    SPUW(rev_mode[1], 0);
#ifndef VERSION_SAMPLER
    for (i = 0; i < 10; i++) {
        _spu_RQ[i] = 0;
    }
#endif
    if (!bHot) {
        SPUW(chan_fm[0], 0);
        SPUW(chan_fm[1], 0);
        SPUW(noise_mode[0], 0);
        SPUW(noise_mode[1], 0);
        SPUW(cd_vol.left, 0);
        SPUW(cd_vol.right, 0);
        SPUW(ex_vol.left, 0);
        SPUW(ex_vol.right, 0);
        _spu_tsa = 0x200;
        _spu_writeByIO(silent_block, sizeof(silent_block));
#ifdef VERSION_SAMPLER
        attr.voice = ~0;
        attr.mask = 0x1F;
        attr.volume.left = 0;
        attr.volume.right = 0;
        attr.pitch = 0x3FFF;
        attr.addr = 0x200;
        attr.adsr.value = 0;
        _spu_addrMode = 0;
        _spu_initVoices(&attr);
        SPUR(key_on[0]) |= 0xFFFF;
        SPUR(key_on[1]) |= 0xFF;
#else
        for (i = 0; i < NUM_VOICES; i++) {
            SPUW(voice[i].volume.left, 0);
            SPUW(voice[i].volume.right, 0);
            SPUW(voice[i].pitch, 0x3fff);
            SPUW(voice[i].addr, 0x200);
            SPUW(voice[i].adsr[0], 0);
            SPUW(voice[i].adsr[1], 0);
        }
        SPUW(key_on[0], 0xFFFF);
        SPUW(key_on[1], 0xFF);
#endif
        _spu_FwaitFs();
        _spu_FwaitFs();
        _spu_FwaitFs();
        _spu_FwaitFs();
#ifdef VERSION_SAMPLER
        SPUR(key_off[0]) |= 0xFFFF;
        SPUR(key_off[1]) |= 0xFF;
#else
        SPUW(key_off[0], 0xFFFF);
        SPUW(key_off[1], 0xFF);
#endif
        _spu_FwaitFs();
        _spu_FwaitFs();
        _spu_FwaitFs();
        _spu_FwaitFs();
    }
    SPUW(spucnt, SPU_CTRL_MASK_MUTE_SPU | SPU_CTRL_MASK_SPU_ENABLE);
    _spu_inTransfer = 1;
    _spu_transferCallback = NULL;
    _spu_IRQCallback = NULL;
    return 0;
}

#ifdef VERSION_SAMPLER
void _spu_initVoices(InitialVoice* attr) {
    int i, reg;
    u32 mask = attr->mask;
    int all = !mask;
    u32 addr;
    u16 start;

    for (i = 0; i < NUM_VOICES; i++) {
        if (attr->voice & (1 << i)) {
            reg = i * 8;
            if (all || (mask & 1)) {
                SPUW_RAW(reg, attr->volume.left);
            }
            if (all || (mask & 2)) {
                SPUW_RAW(reg + 1, attr->volume.right);
            }
            if (all || (mask & 4)) {
                SPUW_RAW(reg + 2, attr->pitch);
            }
            if (all || (mask & 8)) {
                if (!_spu_addrMode) {
                    SPUW_RAW(reg + 3, attr->addr);
                } else {
                    addr = attr->addr;
                    if (_spu_mem_mode && addr % _spu_mem_mode_unit) {
                        addr += _spu_mem_mode_unit;
                    }
                    start = addr >> _spu_mem_mode_plus;
                    SPUW_RAW(reg + 3, start);
                }
            }
            if (all || (mask & 16)) {
                SPUW_RAW(reg + 4, attr->adsr.regs.first);
            }
            if (all || (mask & 16)) {
                SPUW_RAW(reg + 5, attr->adsr.regs.second);
            }
            if (all || (mask & 0x100)) {
                SPUW_RAW(reg + 7, attr->loop_addr);
            }
        }
    }
}
#endif

void _spu_writeByIO(unsigned char* addr, u_long size) {
    unsigned short spustat;
    int num_to_trans;
    unsigned short* cur_pos;
    int spustat_cur;
    int i;
    unsigned short cnt;
#ifndef VERSION_SAMPLER
    unsigned ioTimer;
#endif

    cur_pos = (unsigned short*)addr;
    spustat = SPUR(spustat) & 0x7FF;
    SPUW(trans_addr, _spu_tsa);
    _spu_FwaitFs();
    while (size > 0) {
        num_to_trans = (size > 0x40) ? 0x40 : size;
        for (i = 0; i < num_to_trans; i += 2) {
            SPUW(trans_fifo, *cur_pos++);
        }
        cnt = SPUR(spucnt);
        cnt &= ~SPU_CTRL_MASK_SRAM_TRANSFER_MODE;
        cnt |= SPU_CTRL_MASK_TRANSFER_MANUAL_WRITE;
        SPUW(spucnt, cnt);
        _spu_FwaitFs();
        ioTimer = 0;
        while (SPUR(spustat) & 0x400) {
            if (++ioTimer > IO_TIMEOUT) {
                printf("SPU:T/O [%s]\n", "wait (wrdy H -> L)");
                break;
            }
        }
        _spu_FwaitFs();
        _spu_FwaitFs();
        size -= num_to_trans;
    }
    cnt = SPUR(spucnt);
    cnt &= ~SPU_CTRL_MASK_SRAM_TRANSFER_MODE;
    SPUW(spucnt, cnt);
    ioTimer = 0;
    spustat_cur = SPUR(spustat) & 0x7FF;
    while (spustat_cur != spustat) {
        if (++ioTimer > IO_TIMEOUT) {
            printf("SPU:T/O [%s]\n", "wait (dmaf clear/W)");
            return;
        }
        spustat_cur = SPUR(spustat) & 0x7FF;
    }
}

void _spu_FiDMA(void) {
    DmaCounter timeout;
    unsigned short cnt;

    if (dma_direction == DMA_WRITE) {
        _spu_FwaitFs();
        _spu_FwaitFs();
        _spu_FwaitFs();
    }
    SPUW(spucnt, SPUR(spucnt) & ~SPU_CTRL_MASK_SRAM_TRANSFER_MODE);
    timeout = 0;
    while (SPUR(spucnt) & SPU_CTRL_MASK_SRAM_TRANSFER_MODE) {
        timeout++;
        if (timeout > DMA_TIMEOUT) {
            break;
        }
    }
    if (_spu_transferCallback) {
        _spu_transferCallback();
        return;
    }
    DeliverEvent(0xF0000009, 0x20);
}

void _spu_r_(unsigned char* addr, u16 tsa, unsigned size) {
    unsigned chcr;

    SPUW(trans_addr, tsa);
    _spu_FwaitFs();
    _spu_FwaitFs();
    SPUW(spucnt, SPUR(spucnt) | SPU_CTRL_MASK_TRANSFER_DMA_READ);
    _spu_FwaitFs();
    _spu_FwaitFs();
    _spu_FsetDelayR();
    chcr = DMA_CHCR_READ;
    *dma_spu_madr = (unsigned)addr;
    *dma_spu_bcr = (size << 16) | 0x10;
    dma_direction = DMA_READ;
    *dma_spu_chcr = chcr;
}


int _spu_t(int cmd, ...) {
    unsigned channelControl;
    DmaCounter i;
    unsigned addr;
    va_list args;
    unsigned arg;
    u16 mode;
    u16 cnt;

    va_start(args, cmd);
    switch (cmd) {
    case 2:
        arg = va_arg(args, unsigned);
        _spu_tsa = arg >> _spu_mem_mode_plus;
        _spu_RXX->rxx.trans_addr = _spu_tsa;
        break;
    case 1:
        dma_direction = 0;
        i = 0;
        while (_spu_RXX->rxx.trans_addr != _spu_tsa) {
            if (++i > DMA_TIMEOUT) {
                return -2;
            }
        }
        cnt = _spu_RXX->rxx.spucnt;
        cnt &= ~SPU_CTRL_MASK_SRAM_TRANSFER_MODE;
        cnt |= SPU_CTRL_MASK_TRANSFER_DMA_WRITE;
        _spu_RXX->rxx.spucnt = cnt;
        break;
    case 0:
        dma_direction = 1;
        i = 0;
        while (_spu_RXX->rxx.trans_addr != _spu_tsa) {
            if (++i > DMA_TIMEOUT) {
                return -2;
            }
        }
        cnt = _spu_RXX->rxx.spucnt;
        cnt &= ~SPU_CTRL_MASK_SRAM_TRANSFER_MODE;
        cnt |= SPU_CTRL_MASK_TRANSFER_DMA_READ;
        _spu_RXX->rxx.spucnt = cnt;
        break;
    case 3:
        if (dma_direction == 1) {
            mode = SPU_CTRL_MASK_TRANSFER_DMA_READ;
        } else {
            mode = SPU_CTRL_MASK_TRANSFER_DMA_WRITE;
        }
        i = 0;
        while (
            (_spu_RXX->rxx.spucnt & SPU_CTRL_MASK_SRAM_TRANSFER_MODE) != mode) {
            if (++i > DMA_TIMEOUT) {
                return -2;
            }
        }
        if (dma_direction == 1) {
            _spu_FsetDelayR();
        } else {
            _spu_FsetDelayW();
        }
        arg = va_arg(args, unsigned);
        spu_madr = arg;
        arg = va_arg(args, unsigned);
        spu_bcr = arg / 0x40;
        spu_bcr += (arg % 0x40) ? 1 : 0;
        *dma_spu_madr = spu_madr;
        *dma_spu_bcr = (spu_bcr << 0x10) | 0x10;
        if (dma_direction == 1) {
            channelControl = 0x01000200;
        } else {
            channelControl = 0x01000201;
        }
        *dma_spu_chcr = channelControl;
        break;
    }
    return 0;
}

unsigned _spu_write(unsigned char* addr, unsigned size) {
    if (_spu_transMode) {
        _spu_writeByIO(addr, size);
        return size;
    }
    _spu_t(2, _spu_tsa << _spu_mem_mode_plus);
    _spu_t(1);
    _spu_t(3, addr, size);
    return size;
}

unsigned _spu_read(unsigned char* addr, unsigned size) {
    _spu_t(2, _spu_tsa << _spu_mem_mode_plus);
    _spu_t(0);
    _spu_t(3, addr, size);
    return size;
}

void _spu_FsetRXX(unsigned offset, unsigned value, unsigned mode) {
    if (mode == 0) {
        _spu_RXX->raw[offset] = value;
    } else {
        _spu_RXX->raw[offset] = value >> _spu_mem_mode_plus;
    }
}

unsigned _spu_FsetRXXa(unsigned offset, unsigned unit) {
    unsigned short value;

    if (_spu_mem_mode && (unit % _spu_mem_mode_unit)) {
        unit += _spu_mem_mode_unit;
        unit &= ~_spu_mem_mode_unitM;
    }
    value = unit >> _spu_mem_mode_plus;

    switch (offset) {
    case -1:
        return value & 0xFFFF;
    case -2:
        return unit;
    default:
        _spu_RXX->raw[offset] = value;
        return unit;
    }
}

unsigned _spu_FgetRXXa(unsigned offset, unsigned unit) {
    u16 value = _spu_RXX->raw[offset];

    switch (unit) {
    case -1:
        return value;
    default:
        return value << _spu_mem_mode_plus;
    }
}

#ifndef VERSION_SAMPLER
void _spu_FsetPCR(int low) {
    *dma_dpcr &= 0xFFF8FFFF;
    if (low) {
        *dma_dpcr |= 3 << 16;
    } else {
        *dma_dpcr |= 5 << 16;
    }
}

void _spu_FsetDelayW(void) {
    *spu_delay = (*spu_delay & 0xF0FFFFFF) | 0x20000000;
}

void _spu_FsetDelayR(void) {
    *spu_delay = (*spu_delay & 0xF0FFFFFF) | 0x22000000;
}

void _spu_FwaitFs(void) {
    volatile int i;
    volatile int product;

    product = 13;
    for (i = 0; i < 240; i++) {
        product *= 3;
    }
}
#endif
