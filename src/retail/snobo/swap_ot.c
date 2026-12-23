//! PSYQ=3.5

#include <common.h>
#include <libgpu.h>

extern s32 g_SnoboBufIdx;
extern u32 g_SnoboOtBuf[2][0x1000];
extern u8 g_SnoboPrimBuf[2][0xD000];
extern u32* g_SnoboOt;
extern u8* g_SnoboPrimPtr;

void SnoboSwapDrawBuffers(void) {
    g_SnoboBufIdx ^= 1;
    g_SnoboOt = g_SnoboOtBuf[g_SnoboBufIdx];
    ClearOTagR(g_SnoboOt, 0x1000);
    g_SnoboPrimPtr = g_SnoboPrimBuf[g_SnoboBufIdx];
}
