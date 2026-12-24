//! PSYQ=3.3
// Provenance: psyz (decomp/src/libpress/libpress.c), see docs/sdk-sources.md.
// Note: MDEC_reset (264 B) and timeout (308 B) differ by a single WAW load-delay nop
// not emitted by maspsx after `MDEC_DMA_READ(1, chcr); MDEC_CONTROL(0x60000000);`
// and are kept in nonmatching/sdk/libpress/libpress_nop.c.

#include <common.h>
#include <libetc.h>
#include <libpress.h>

typedef struct {
    u_char iq_y[64];
    u_char iq_c[64];
    short dct[64];
} DECDCTENV;

void MDEC_reset(int mode);
void MDEC_in(u_long* buf, int size);
void MDEC_out(u_long* buf, int size);
int MDEC_in_sync(void);
int MDEC_out_sync(void);
int timeout(char* name);

extern u32 mdec_iq[];
extern u32 mdec_coef[];

extern volatile u32* mdec_d0_madr;
extern volatile u32* mdec_d0_bcr;
extern volatile u32* mdec_d0_chcr;
extern volatile u32* mdec_d1_madr;
extern volatile u32* mdec_d1_bcr;
extern volatile u32* mdec_d1_chcr;
extern volatile u32* mdec0;
extern volatile u32* mdec1;
extern volatile u32* mdec_d_pcr;

#define MDEC_COMMAND(value) (*mdec0 = (value))
#define MDEC_READ_STATUS() (*mdec1)
#define MDEC_DMA_READ(channel, reg) (*mdec_d##channel##_##reg)
#define MDEC_DMA_WRITE(channel, reg, value) (*mdec_d##channel##_##reg = (value))
#define MDEC_DMA_ENABLE() (*mdec_d_pcr |= 0x88)
#define MDEC_ADDRESS(buf) ((u32)(buf))

void DecDCTReset(int mode) {
    if (mode == 0)
        ResetCallback();
    MDEC_reset(mode);
}

DECDCTENV* DecDCTGetEnv(DECDCTENV* env) {
    int i;
    u32 *dst, *src;
    dst = (u32*)env->iq_y;
    src = &mdec_iq[1];
    for (i = 15; i != -1; i--)
        *dst++ = *src++;
    dst = (u32*)env->iq_c;
    src = &mdec_iq[17];
    for (i = 15; i != -1; i--)
        *dst++ = *src++;
    dst = (u32*)env->dct;
    src = &mdec_coef[1];
    for (i = 31; i != -1; i--)
        *dst++ = *src++;
    return env;
}

DECDCTENV* DecDCTPutEnv(DECDCTENV* env) {
    int i;
    u32 *dst1, *src1, *dst2, *src2;
    dst1 = &mdec_iq[1];
    src1 = (u32*)env->iq_y;
    for (i = 15; i != -1; i--)
        *dst1++ = *src1++;
    dst2 = &mdec_iq[17];
    src2 = (u32*)env->iq_c;
    for (i = 15; i != -1; i--)
        *dst2++ = *src2++;
    return env;
}

int DecDCTBufSize(u_long* bs) {
    return *(u_short*)bs;
}

void DecDCTin(u_long* buf, int mode) {
    if (mode & 1)
        *(u32*)buf &= ~0x08000000;
    else
        *(u32*)buf |= 0x08000000;
    if (mode & 2)
        *(u32*)buf |= 0x02000000;
    else
        *(u32*)buf &= ~0x02000000;
    MDEC_in(buf, *(u_short*)buf);
}

void DecDCTout(u_long* buf, int size) {
    MDEC_out(buf, size);
}

int DecDCTinSync(int mode) {
    return MDEC_in_sync();
}

int DecDCToutSync(int mode) {
    return MDEC_out_sync();
}

DecDCCb DecDCTinCallback(DecDCCb cb) {
    return (DecDCCb)DMACallback(0, cb);
}

DecDCCb DecDCToutCallback(DecDCCb cb) {
    return (DecDCCb)DMACallback(1, cb);
}

void MDEC_in(u_long* buf, int size) {
    MDEC_in_sync();
    MDEC_DMA_ENABLE();
    MDEC_DMA_WRITE(0, madr, MDEC_ADDRESS(buf) + 4);
    MDEC_DMA_WRITE(0, bcr, (((u32)size >> 5) << 16) | 0x20);
    MDEC_COMMAND(*(u32*)buf);
    MDEC_DMA_WRITE(0, chcr, 0x01000201);
}

void MDEC_out(u_long* buf, int size) {
    MDEC_out_sync();
    MDEC_DMA_ENABLE();
    MDEC_DMA_WRITE(1, chcr, 0);
    MDEC_DMA_WRITE(1, madr, MDEC_ADDRESS(buf));
    MDEC_DMA_WRITE(1, bcr, (((u32)size >> 5) << 16) | 0x20);
    MDEC_DMA_WRITE(1, chcr, 0x01000200);
}

int MDEC_in_sync(void) {
    volatile int retries = 0x100000;
    while (MDEC_READ_STATUS() & 0x20000000) {
        if (--retries == -1) {
            timeout("MDEC_in_sync");
            return -1;
        }
    }
    return 0;
}

int MDEC_out_sync(void) {
    volatile int retries = 0x100000;
    while (MDEC_DMA_READ(1, chcr) & 0x01000000) {
        if (--retries == -1) {
            timeout("MDEC_out_sync");
            return -1;
        }
    }
    return 0;
}
