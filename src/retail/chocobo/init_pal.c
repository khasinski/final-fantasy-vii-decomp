//! PSYQ=4.0 CC1=2.7.2 UNROLL=true

#include <common.h>
#include <libetc.h>
#include <libgte.h>
#include <libgpu.h>
#include <game.h>

#define NUM_CHOCOBO 6

typedef struct {
    /* 0x00 */ s8 type;
    /* 0x01 */ s8 unk1;
    /* 0x02 */ u8 unk2[0x8];
    /* 0x0A */ s16 unkA;
    /* 0x0C */ u8 unkC[0x8];
} ChocoboTrackEvent;

typedef struct {
    /* 0x00 */ u8 pad00[0x14];
    /* 0x14 */ ChocoboTrackEvent event;
} ChocoboEventState;

typedef struct {
    /* 0x00 */ u8 pad00[0x38];
    /* 0x38 */ ChocoboTrackEvent* events;
} ChocoboTrack;

typedef struct {
    /* 0x00 */ u8 pad00[0x0C];
    /* 0x0C */ ChocoboTrack* track;
} ChocoboTrackHolder;

typedef struct {
    /* 0x00 */ s32 unk0;
} ChocoboModeFlags;

typedef struct {
    /* 0x00 */ void* modelData;
} ChocoboModelHolder;

typedef struct {
    /* 0x00000 */ u_long ot[0x1000];
    /* 0x04000 */ u8 unk4000[0x10];
    /* 0x04010 */ POLY_FT4 prims[2500];
    /* 0x1C6B0 */ POLY_F4 unk1C6B0[NUM_CHOCOBO];
    /* 0x1C740 */ POLY_FT4 unk1C740;
    /* 0x1C768 */ u8 unk1C768[0x18];
    /* 0x1C780 */ POLY_F4 unk1C780;
    /* 0x1C798 */ u8 unk1C798[0x28];
    /* 0x1C7C0 */ POLY_FT4 unk1C7C0;
    /* 0x1C7E8 */ u_long ot2[4];
    /* 0x1C7F8 */ POLY_G3 polys[250];
    /* 0x1E350 */ POLY_F4 bg;
    /* 0x1E368 */ POLY_FT4 unk1E368[5][3];
    /* 0x1E5C0 */ POLY_FT4 unk1E5C0[5][3];
    /* 0x1E818 */ POLY_FT4 unk1E818[5][3];
    /* 0x1EA70 */ DRAWENV draw;
    /* 0x1EACC */ DISPENV disp;
} ChocoboGpuBuffer;

extern RECT g_ChocoboClearRect;
extern s32 g_ChocoboBssStart;
extern s32 g_ChocoboBssEnd;
extern ChocoboGpuBuffer g_ChocoboBuffers[2];
extern s16 g_ChocoboState0;
extern s16 g_ChocoboState1;
extern s16 g_ChocoboState2;
extern ChocoboEventState g_ChocoboEventState;
extern ChocoboTrackHolder g_ChocoboTrackHolder;
extern ChocoboModeFlags g_ChocoboModeFlags;
extern POLY_FT4 g_ChocoboGaugeTemplateA;
extern POLY_FT4 g_ChocoboGaugeTemplateB;
extern ChocoboModelHolder g_ChocoboModelHolder;

void srand(u32 seed);
void ChocoboRaceInit(void);
void ChocoboLoadTextures(void);
void ChocoboLoadTrackData(s32 course, s32 bg);
void ChocoboInitModels(void* data, s32 course);
void ChocoboInitTrackProps(void);

void ChocoboInitPal(void) {
    RECT rect;
    s32* ptr;
    POLY_F4* p0;
    POLY_F4* p1;
    s32 i;

    rect = g_ChocoboClearRect;
    ptr = &g_ChocoboBssStart;
    for (;;) {
        if (ptr == &g_ChocoboBssEnd) {
            break;
        }
        *ptr = 0;
        ptr++;
    }
    SetGeomOffset(160, 120);
    SetGeomScreen(270);
    SetDispMask(1);
    SetDefDrawEnv(&g_ChocoboBuffers[0].draw, 0, 0, 320, 232);
    SetDefDrawEnv(&g_ChocoboBuffers[1].draw, 0, 240, 320, 232);
    g_ChocoboBuffers[1].draw.tpage = g_ChocoboBuffers[0].draw.tpage = GetTPage(0, 1, 0, 0);
    g_ChocoboBuffers[1].draw.isbg = g_ChocoboBuffers[0].draw.isbg = 0;
    SetDefDispEnv(&g_ChocoboBuffers[0].disp, 0, 240, 320, 232);
    g_ChocoboBuffers[0].disp.screen.y = 24;
    SetDefDispEnv(&g_ChocoboBuffers[1].disp, 0, 0, 320, 232);
    g_ChocoboBuffers[1].disp.screen.y = 24;
    g_ChocoboBuffers[0].draw.dfe = g_ChocoboBuffers[1].draw.dfe = 1;
    ClearOTagR(g_ChocoboBuffers[0].ot, LEN(g_ChocoboBuffers[0].ot));
    ClearOTagR(g_ChocoboBuffers[1].ot, LEN(g_ChocoboBuffers[1].ot));
    ClearOTag(g_ChocoboBuffers[0].ot2, LEN(g_ChocoboBuffers[0].ot2));
    ClearOTag(g_ChocoboBuffers[1].ot2, LEN(g_ChocoboBuffers[1].ot2));
    ClearImage(&rect, 0, 0, 0);
    SetBackColor(64, 64, 64);
    SetDispMask(1);
    PutDispEnv(&g_ChocoboBuffers[0].disp);
    PutDrawEnv(&g_ChocoboBuffers[1].draw);
    srand(VSync(-1));
    ChocoboRaceInit();
    g_ChocoboState0 = 0;
    g_ChocoboState1 = 0;
    g_ChocoboState2 = 0;
    ChocoboLoadTextures();
    ChocoboLoadTrackData(Savemap.memory_bank_3[7], Savemap.memory_bank_3[0x17]);
    g_ChocoboEventState.event = *g_ChocoboTrackHolder.track->events;
    if (g_ChocoboModeFlags.unk0) {
        g_ChocoboEventState.event.type = -1;
    }
    g_ChocoboEventState.event.type = -1;
    p0 = g_ChocoboBuffers[0].unk1C6B0;
    p1 = g_ChocoboBuffers[1].unk1C6B0;
    for (i = 0; i < NUM_CHOCOBO; i++) {
        SetPolyF4(&p0[i]);
        SetPolyF4(&p1[i]);
        p0[i].r0 = (i & 2) ? 255 : 0;
        p0[i].g0 = (i & 4) ? 255 : 0;
        p0[i].b0 = (i & 1) ? 255 : 0;
        p1[i].r0 = (i & 2) ? 255 : 0;
        p1[i].g0 = (i & 4) ? 255 : 0;
        p1[i].b0 = (i & 1) ? 255 : 0;
    }
    g_ChocoboBuffers[0].bg.x0 = g_ChocoboBuffers[0].bg.x2 = g_ChocoboBuffers[0].bg.y0 = g_ChocoboBuffers[0].bg.y1 = 0;
    g_ChocoboBuffers[0].bg.x1 = g_ChocoboBuffers[0].bg.x3 = 320;
    g_ChocoboBuffers[0].bg.y2 = g_ChocoboBuffers[0].bg.y3 = 232;
    SetPolyF4(&g_ChocoboBuffers[0].bg);
    SetSemiTrans(&g_ChocoboBuffers[0].bg, 1);
    g_ChocoboBuffers[1].bg = g_ChocoboBuffers[0].bg;

    g_ChocoboBuffers[0].unk1C740 = g_ChocoboGaugeTemplateA;
    SetPolyFT4(&g_ChocoboBuffers[0].unk1C740);
    SetSemiTrans(&g_ChocoboBuffers[0].unk1C740, 1);
    g_ChocoboBuffers[0].unk1C740.clut = GetClut(576, 128);
    g_ChocoboBuffers[0].unk1C740.tpage = GetTPage(0, 0, 384, 0);
    g_ChocoboBuffers[1].unk1C740 = g_ChocoboBuffers[0].unk1C740;

    g_ChocoboBuffers[0].unk1C7C0 = g_ChocoboGaugeTemplateB;
    SetPolyFT4(&g_ChocoboBuffers[0].unk1C7C0);
    SetSemiTrans(&g_ChocoboBuffers[0].unk1C7C0, 1);
    g_ChocoboBuffers[0].unk1C7C0.clut = GetClut(576, 129);
    g_ChocoboBuffers[0].unk1C7C0.tpage = GetTPage(0, 0, 384, 0);
    g_ChocoboBuffers[1].unk1C7C0 = g_ChocoboBuffers[0].unk1C7C0;

    SetPolyF4(&g_ChocoboBuffers[0].unk1C780);
    g_ChocoboBuffers[0].unk1C780.x0 = g_ChocoboBuffers[0].unk1C780.x2 = 25;
    g_ChocoboBuffers[0].unk1C780.x1 = g_ChocoboBuffers[0].unk1C780.x3 = 30;
    g_ChocoboBuffers[0].unk1C780.y2 = g_ChocoboBuffers[0].unk1C780.y3 = 209;
    g_ChocoboBuffers[1].unk1C780 = g_ChocoboBuffers[0].unk1C780;
    ChocoboInitModels(g_ChocoboModelHolder.modelData, Savemap.memory_bank_3[7]);
    ChocoboInitTrackProps();
}
