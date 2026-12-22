//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include "main/main_private.h"

#define TIM_HAS_CLUT 8

// Sends a TIM to VRAM
void SysLoadUncompressImg(u8* tim) {
    if (((u32*)tim)[1] & TIM_HAS_CLUT) {
        LoadImage((RECT*)(tim + 12), (u_long*)(tim + 20));
        tim += (((u32*)tim)[2] >> 2) << 2;
    }
    LoadImage((RECT*)(tim + 12), (u_long*)(tim + 20));
}

void SysLoadDrawSync(void) { DrawSync(0); }
