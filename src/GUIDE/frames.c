//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "frame.h"
#include <libetc.h>

extern DISPENV g_Display[2];
extern DISPENV g_SavedDisplay[2];
extern DRAWENV g_Draw[2];
extern GsOT g_OrderingTables[2];
extern s32 g_MaxDepth;
extern char g_TimingFormat[], g_PacketFormat[], g_CountdownFormat[];
extern s32 g_DebugFont[8];

void GuideAdjustDisplay(DISPENV* display, DISPENV* saved) {
    DISPENV* next;

    if (!(g_Pad2 & (PADRup | PADRdown | PADRleft | PADRright))) {
        if (g_Pad2 & PADLup) {
            g_DebugY -= 4;
        }
        if (g_Pad2 & PADLdown) {
            g_DebugY += 4;
        }
        if (g_Pad2 & PADLleft) {
            g_DebugX -= 4;
        }
        if (g_Pad2 & PADLright) {
            g_DebugX += 4;
        }
    }
    if (g_Pad2 & PADR1) {
        g_DebugX = g_DebugY = 0;
    }
    SetDefDispEnv(display, (g_DebugX + saved->disp.x) & 0x3FF, (g_DebugY + saved->disp.y) & 0x1FF, saved->disp.w,
                  saved->disp.h);
    // While panning, both buffers display the first saved rectangle.
    next = saved;
    if (!g_DebugX && !g_DebugY) {
        next++;
    }
    SetDefDispEnv(display + 1, (g_DebugX + next->disp.x) & 0x3FF, (g_DebugY + next->disp.y) & 0x1FF, next->disp.w,
                  next->disp.h);
}

void GuideApplyBuffers(void) {
    PutDispEnv(&g_Display[g_Buffer]);
    PutDrawEnv(&g_Draw[g_Buffer]);
}

void GuideFrameLoop(s32 width, s32 height, s32 firstBuffer, GuideCallback update, GuideCallback draw,
                    s32 (*running)(void)) {
    s32 i;
    s32 ticks = 0;
    // The original debug print reads both before the first sample. Retail starts with debug off.
    s32 cpuTicks, gpuTicks;
    s32 step;
    s32 used;

    SetDefDispEnv(&g_Display[0], 0, height, width, height);
    SetDefDispEnv(&g_Display[1], 0, 0, width, height);
    SetDefDrawEnv(&g_Draw[0], 0, 0, width, height);
    SetDefDrawEnv(&g_Draw[1], 0, height, width, height);
    g_Draw[0].isbg = 0;
    setRGB0(&g_Draw[0], 100, 0, 0);
    g_Draw[1].isbg = 0;
    setRGB0(&g_Draw[1], 100, 0, 0);
    g_SavedDisplay[0] = g_Display[0];
    g_SavedDisplay[1] = g_Display[1];
    for (i = 0; i < 2; i++) {
        g_OrderingTables[i].length = g_DepthBits;
        g_OrderingTables[i].org = g_TagPool + (i << g_DepthBits);
    }
    g_Width = width;
    g_Height = height;
    g_Buffer = firstBuffer;
    GuideSetOffsets(g_Display[1].disp.x, g_Display[1].disp.y, g_Display[0].disp.x, g_Display[0].disp.y);
    GuideResetClock();
    GuideApplyBuffers();

    do {
        g_Buffer ^= 1;
        GuideBeginFrame();
        GuidePollInput();
        if (update) {
            update();
        }
        if (draw) {
            draw();
        }
        // The clock sample comes from the previous frame.
        step = ticks / 260;
        if (step > 4) {
            step = 4;
        }
        g_TicksA += step;
        g_TicksB += step;
        g_CountdownA -= step;
        g_CountdownB -= step;
        if (g_FrameDebug) {
            FntPrint(g_TimingFormat, cpuTicks, gpuTicks, ticks);
            used = GuidePacketCursor() - (g_Packets + g_Buffer * g_PacketCapacity);
            if (g_MaxPacketBytes < used) {
                g_MaxPacketBytes = used;
            }
            FntPrint(g_PacketFormat, used, g_MaxPacketBytes);
            if (g_FrameDebug) {
                GuideAdjustDisplay(g_Display, g_SavedDisplay);
            }
        }

        cpuTicks = GuideReadClock();
        DrawSync(0);
        gpuTicks = GuideReadClock();
        VSync(g_Sync == 1 ? 0 : g_Sync);
        ticks = GuideReadClock();
        GuideResetClock();
        GuideSwapBuffers();
        ResetGraph(1);
        GsSortClear(0, 0, 0, &g_OrderingTables[g_Buffer]);
        DrawOTag((OT_TYPE*)(g_OrderingTables[g_Buffer].org + g_MaxDepth));
        GuideApplyBuffers();
        if (g_FrameDebug) {
            FntPrint(g_CountdownFormat, g_CountdownA);
            if (g_Input2 == PADRleft) {
                g_ShowStats ^= 1;
            }
            if (g_ShowStats) {
                FntFlush(-1);
            }
        }
    } while (!running || running());
}

void GuideShowStats(s32 show) {
    if (!show) {
        g_ShowStats = 0;
    } else {
        g_ShowStats = 1;
    }
}

void GuideSetFont(s32 tx, s32 ty, s32 x, s32 y, s32 w, s32 h, s32 background, s32 capacity) {
    g_DebugFont[0] = tx;
    g_DebugFont[1] = ty;
    g_DebugFont[2] = x;
    g_DebugFont[3] = y;
    g_DebugFont[4] = w;
    g_DebugFont[5] = h;
    g_DebugFont[6] = background;
    g_DebugFont[7] = capacity;
    GuideOpenDebugFont();
}

void GuideOpenDebugFont(void) {
    if (g_FrameDebug) {
        DrawSync(0);
        FntLoad(g_DebugFont[0], g_DebugFont[1]);
        SetDumpFnt(
            FntOpen(g_DebugFont[2], g_DebugFont[3], g_DebugFont[4], g_DebugFont[5], g_DebugFont[6], g_DebugFont[7]));
        DrawSync(0);
    }
}
