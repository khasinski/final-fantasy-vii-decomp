#include "common.h"

// memcpy: 16 bytes at a time, then the rest byte by byte (s and d word aligned when
// n >= 16).
void func_8001C1C0_c(u8* d, u8* s, u32 n) __asm__("SysMemCopy");
void func_8001C1C0_c(u8* d, u8* s, u32 n) {
    s32 a, b, c, e;
    while (n >= 16) {
        a = ((s32*)s)[0]; b = ((s32*)s)[1]; c = ((s32*)s)[2]; e = ((s32*)s)[3];
        s += 16;
        ((s32*)d)[0] = a; ((s32*)d)[1] = b; ((s32*)d)[2] = c; ((s32*)d)[3] = e;
        n -= 16;
        d += 16;
    }
    while (n != 0) { *(s8*)d++ = *(s8*)s++; n--; }
}
