//! PSYQ=3.3
// Non-matching functions from LIBPRESS.OBJ (MDEC_reset 264 B, timeout 308 B).
// Provenance: psyz (decomp/src/libpress/libpress.c).
//
// Blocker: exact 0-diff match in both functions EXCEPT a single missing `nop`
// after `lw $r, 0($r)` before `lui $r, 0x6000` (from `MDEC_DMA_READ(1, chcr);
// MDEC_CONTROL(0x60000000);`). Original aspsx 2.21 inserts a load-delay nop
// for the WAW hazard on `$r`, whereas maspsx does not.

#include <common.h>
#include <libpress.h>

int printf(const char* fmt, ...);
void exit(void);
void MDEC_in(u_long* buf, int size);

extern u32 mdec_iq[];
extern u32 mdec_coef[];
extern volatile u32* mdec_d0_madr;
extern volatile u32* mdec_d0_chcr;
extern volatile u32* mdec_d1_madr;
extern volatile u32* mdec_d1_chcr;
extern volatile u32* mdec1;

#define MDEC_CONTROL(value) (*mdec1 = (value))
#define MDEC_READ_STATUS() (*mdec1)
#define MDEC_DMA_READ(channel, reg) (*mdec_d##channel##_##reg)
#define MDEC_DMA_WRITE(channel, reg, value) (*mdec_d##channel##_##reg = (value))

void MDEC_reset(int mode) {
    switch (mode) {
    case 0:
        MDEC_CONTROL(0x80000000);
        MDEC_DMA_WRITE(0, chcr, 0);
        MDEC_DMA_WRITE(1, chcr, 0);
        MDEC_CONTROL(0x60000000);
        MDEC_in((u_long*)mdec_iq, 32);
        MDEC_in((u_long*)mdec_coef, 32);
        return;
    case 1:
        MDEC_CONTROL(0x80000000);
        MDEC_DMA_WRITE(0, chcr, 0);
        MDEC_DMA_WRITE(1, chcr, 0);
        MDEC_DMA_READ(1, chcr);
        MDEC_CONTROL(0x60000000);
        return;
    default:
        printf("MDEC_rest:bad option(%d)\n", mode);
        exit();
        return;
    }
}

static const char timeout_dma[] = "\t DMA=(%d,%d), ADDR=(0x%08x->0x%08x)\n";
static const char timeout_fifo[] = "\t FIFO=(%d,%d),BUSY=%d,DREQ=(%d,%d),RGB24=%d,STP=%d\n";

int timeout(char* name) {
    u32 status;
    printf("%s timeout:\n", name);
    status = MDEC_READ_STATUS();
    printf(timeout_dma, (u32)(MDEC_DMA_READ(0, chcr) >> 24) & 1, (u32)(MDEC_DMA_READ(1, chcr) >> 24) & 1,
           (u32)MDEC_DMA_READ(0, madr), (u32)MDEC_DMA_READ(1, madr));
    printf(timeout_fifo, (~status >> 31) & 1, (status >> 30) & 1, (status >> 29) & 1, (status >> 28) & 1,
           (status >> 27) & 1, (status >> 25) & 1, (status >> 23) & 1);
    MDEC_CONTROL(0x80000000);
    MDEC_DMA_WRITE(0, chcr, 0);
    MDEC_DMA_WRITE(1, chcr, 0);
    MDEC_DMA_READ(1, chcr);
    MDEC_CONTROL(0x60000000);
    return 0;
}
