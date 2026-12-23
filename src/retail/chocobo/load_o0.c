//! PSYQ=4.0 CC1=2.7.2 O=0

#include <common.h>
#include <libgte.h>
#include <libgpu.h>
#include <game.h>

#if defined(RETAIL_JP_INT)
#define CHOCOBO_LBA_TEX_0 0x4D0
#define CHOCOBO_LBA_TEX_1 0x4D1
#define CHOCOBO_LBA_TEX_2 0x4CF
#define CHOCOBO_LBA_TEX_3 0x4CE
#else
#define CHOCOBO_LBA_TEX_0 0x4C2
#define CHOCOBO_LBA_TEX_1 0x4C3
#define CHOCOBO_LBA_TEX_2 0x4C1
#define CHOCOBO_LBA_TEX_3 0x4C0
#endif

extern u8 g_ChocoboTexBuf[2][0x4000];

void ChocoboLoadTextures(void) {
    SysCdromStartLoadLzs(CHOCOBO_LBA_TEX_0, 0x1000, (u_long*)&g_ChocoboTexBuf[0][0x2000], NULL);
    do {
    } while (SystemCdromReadChain());
    SysCdromStartLoadLzs(CHOCOBO_LBA_TEX_1, 0x1000, (u_long*)&g_ChocoboTexBuf[0][0x3000], NULL);
    do {
    } while (SystemCdromReadChain());
    SysCdromStartLoadLzs(CHOCOBO_LBA_TEX_2, 0x800U, (u_long*)&g_ChocoboTexBuf[1][0xC00], NULL);
    do {
    } while (SystemCdromReadChain());
    SysCdromStartLoadLzs(CHOCOBO_LBA_TEX_3, 0x800U, (u_long*)&g_ChocoboTexBuf[1][0x1400], NULL);
    do {
    } while (SystemCdromReadChain());
}
