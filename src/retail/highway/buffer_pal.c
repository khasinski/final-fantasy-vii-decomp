//! PSYQ=3.3

#include <common.h>
#include <libgte.h>
#include <libgpu.h>

typedef struct {
    /* 0x00000 */ DRAWENV draw;
    /* 0x0005C */ DISPENV disp;
    /* 0x00070 */ u_long hudOt[10];
    /* 0x00098 */ u_long ot[0x1000];
    /* 0x04098 */ char pad4098[0xFA0];
    /* 0x05038 */ u_long bgOt[0x14];
    /* 0x05088 */ u8 prims[0x1F2D8];
} HighwayBuffer;

extern HighwayBuffer g_HighwayBuffers[2];
extern HighwayBuffer* g_HighwayBufferPtr;

void HighwayPrimsInit(void* prims);
void HighwayPrimCursorsReset(void* prims);

void HighwayBuffersInit(void) {
    SetDefDrawEnv(&g_HighwayBuffers[0].draw, 0, 0, 320, 240);
    SetDefDispEnv(&g_HighwayBuffers[0].disp, 0, 240, 320, 240);
    SetDefDrawEnv(&g_HighwayBuffers[1].draw, 0, 240, 320, 240);
    SetDefDispEnv(&g_HighwayBuffers[1].disp, 0, 0, 320, 240);
    g_HighwayBuffers[0].disp.screen.y = 24;
    g_HighwayBuffers[1].disp.screen.y = 24;
    g_HighwayBuffers[0].draw.isbg = 0;
    g_HighwayBuffers[1].draw.isbg = 0;
    setRGB0(&g_HighwayBuffers[0].draw, 0, 0, 0);
    setRGB0(&g_HighwayBuffers[1].draw, 0, 0, 0);
    SetGeomOffset(160, 120);
    SetGeomScreen(300);
    SetDispMask(1);
    SetBackColor(0x80, 0x80, 0x80);
    SetFarColor(0, 0, 0);
    SetFogNearFar(6500, 11500, 300);
    HighwayPrimsInit(&g_HighwayBuffers[0].prims);
    HighwayPrimsInit(&g_HighwayBuffers[1].prims);
    HighwayPrimCursorsReset(&g_HighwayBuffers[0].prims);
    HighwayPrimCursorsReset(&g_HighwayBuffers[1].prims);
    ClearOTagR(g_HighwayBuffers[0].ot, LEN(g_HighwayBuffers[0].ot));
    ClearOTagR(g_HighwayBuffers[1].ot, LEN(g_HighwayBuffers[1].ot));
    ClearOTagR(g_HighwayBuffers[0].bgOt, LEN(g_HighwayBuffers[0].bgOt));
    ClearOTagR(g_HighwayBuffers[1].bgOt, LEN(g_HighwayBuffers[1].bgOt));
    ClearOTagR(g_HighwayBuffers[0].hudOt, LEN(g_HighwayBuffers[0].hudOt));
    ClearOTagR(g_HighwayBuffers[1].hudOt, LEN(g_HighwayBuffers[1].hudOt));
    g_HighwayBufferPtr = &g_HighwayBuffers[0];
}
