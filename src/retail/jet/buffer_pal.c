//! PSYQ=3.3 FORCE_MEM=true FORCE_ADDR=true COMM=true

#include <common.h>
#include <libgte.h>
#include <libgpu.h>

typedef struct {
    /* 0x0000 */ DRAWENV draw;
    /* 0x005C */ DISPENV disp;
    /* 0x0070 */ u_long ot[0x1000];
    /* 0x4070 */ u_long unk4070[10];
    /* 0x4098 */ u_long ot2[0xB4];
    /* 0x4368 */ u8 prims[0xE2F4];
} JetBuffer;

extern JetBuffer g_JetBuffers[2];
extern JetBuffer* g_JetBufferPtr[1];

void JetPrimsInit(void* prims);
void JetPrimCursorsReset(void* prims);

void JetBuffersInit(void) {
    SetDefDrawEnv(&g_JetBuffers[0].draw, 0, 0, 320, 240);
    SetDefDispEnv(&g_JetBuffers[0].disp, 0, 240, 320, 240);
    SetDefDrawEnv(&g_JetBuffers[1].draw, 0, 240, 320, 240);
    SetDefDispEnv(&g_JetBuffers[1].disp, 0, 0, 320, 240);
    g_JetBuffers[0].disp.screen.y = 24;
    g_JetBuffers[1].disp.screen.y = 24;
    g_JetBuffers[0].draw.isbg = 0;
    g_JetBuffers[1].draw.isbg = 0;
    setRGB0(&g_JetBuffers[0].draw, 0, 0, 8);
    setRGB0(&g_JetBuffers[1].draw, 0, 0, 8);
    SetGeomOffset(160, 160);
    SetGeomScreen(256);
    SetDispMask(1);
    SetBackColor(0x80, 0x80, 0x80);
    SetFarColor(0, 0, 8);
    JetPrimsInit(&g_JetBuffers[0].prims);
    JetPrimsInit(&g_JetBuffers[1].prims);
    JetPrimCursorsReset(&g_JetBuffers[0].prims);
    JetPrimCursorsReset(&g_JetBuffers[1].prims);
    ClearOTagR(g_JetBuffers[0].ot, LEN(g_JetBuffers[0].ot));
    ClearOTagR(g_JetBuffers[1].ot, LEN(g_JetBuffers[1].ot));
    ClearOTagR(g_JetBuffers[0].ot2, LEN(g_JetBuffers[0].ot2));
    ClearOTagR(g_JetBuffers[1].ot2, LEN(g_JetBuffers[1].ot2));
    *g_JetBufferPtr = &g_JetBuffers[0];
}
