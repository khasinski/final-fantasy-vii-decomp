//! PSYQ=3.3

#include <common.h>
#include <libgpu.h>

extern RECT g_CondorHpRect;

void CondorReadFile(s32 fileIdx, s32 size, void* dst);

s32 CondorLoadMapVram(s32 x, s32 y, s32 cx, s32 cy) {
    u32 unused[6];

    CondorReadFile(1, 0x48000, (void*)0x801B0000);

    g_CondorHpRect.x = cx;
    g_CondorHpRect.y = cy;
    g_CondorHpRect.w = 0x100;
    g_CondorHpRect.h = 1;
    LoadImage(&g_CondorHpRect, (u_long*)0x801B0014);
    DrawSync(0);

    g_CondorHpRect.x = cx;
    g_CondorHpRect.y = cy + 8;
    g_CondorHpRect.w = 0x100;
    g_CondorHpRect.h = 1;
    LoadImage(&g_CondorHpRect, (u_long*)0x801B0014);
    DrawSync(0);

    g_CondorHpRect.x = x;
    g_CondorHpRect.y = y;
    g_CondorHpRect.w = 0x100;
    g_CondorHpRect.h = 0x200;
    LoadImage(&g_CondorHpRect, (u_long*)0x801B0220);
    DrawSync(0);

    CondorReadFile(2, 0x48000, (void*)0x801B0000);

    g_CondorHpRect.x = x + 0x100;
    g_CondorHpRect.y = y;
    g_CondorHpRect.w = 0x100;
    g_CondorHpRect.h = 0x200;
    LoadImage(&g_CondorHpRect, (u_long*)0x801B0000);
    DrawSync(0);

    CondorReadFile(5, 0x130000, (void*)0x80168000);

    g_CondorHpRect.x = 0;
    g_CondorHpRect.y = 0x1F1;
    g_CondorHpRect.w = 0x100;
    g_CondorHpRect.h = 1;
    LoadImage(&g_CondorHpRect, (u_long*)0x80168014);
    DrawSync(0);

    return 0;
}
