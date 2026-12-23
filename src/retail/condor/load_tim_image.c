//! PSYQ=3.3

#include <common.h>
#include <libgpu.h>

extern RECT g_CondorLoadRect;

s32 CondorLoadTimImage(u32 off, s32 x, s32 y, s32 cx, s32 cy) {
    TIM_IMAGE tim;
    s32 ret;

    OpenTIM((u_long*)(0x801B0000 + ((off >> 2) << 2)));
    ReadTIM(&tim);
    ret = 0;

    if (tim.paddr != NULL) {
        g_CondorLoadRect.x = x;
        g_CondorLoadRect.y = y;
        g_CondorLoadRect.w = tim.prect->w;
        g_CondorLoadRect.h = tim.prect->h;
        LoadImage(&g_CondorLoadRect, tim.paddr);
        ret = tim.prect->w | (tim.prect->h << 16);
    }

    if (tim.caddr != NULL) {
        g_CondorLoadRect.x = cx;
        g_CondorLoadRect.y = cy;
        g_CondorLoadRect.w = tim.crect->w;
        g_CondorLoadRect.h = tim.crect->h;
        LoadImage(&g_CondorLoadRect, tim.caddr);
    }

    DrawSync(0);
    return ret;
}
