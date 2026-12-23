//! PSYQ=4.0 CC1=2.7.2 O=0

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
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ ChocoboTrackEvent event;
    /* 0x28 */ s16 unk28;
    /* 0x2A */ s16 unk2A;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 fadeSpeed;
} ChocoboEventState;

typedef struct {
    /* 0x00 */ s32 count;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ void* segments;
    /* 0x0C */ u8 pad0C[0x2C];
    /* 0x38 */ ChocoboTrackEvent* events;
} ChocoboTrack;

typedef struct {
    /* 0x00 */ s32 count;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ u32 unk8;
    /* 0x0C */ ChocoboTrack* track;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ s16 unk1C;
    /* 0x1E */ s16 unk1E;
    /* 0x20 */ s32 unk20;
} ChocoboTrackHolder;

typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ u8 unk4[0x18];
    /* 0x1C */ s32 unk1C;
} ChocoboModeFlags;

typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ u32 pressed;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
} ChocoboPadState;

typedef struct {
    /* 0x00 */ u8 pad00[0x94];
    /* 0x94 */ s16 unk94;
    /* 0x96 */ s16 unk96;
} ChocoboRacerState;

typedef struct {
    /* 0x00 */ void* modelData;
} ChocoboModelHolder;

typedef struct {
    /* 0x00 */ s16 opcode;
    /* 0x02 */ s16 pad;
    /* 0x04 */ s32 params[5];
} ChocoboAkaoCmd;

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
extern ChocoboPadState g_ChocoboPadState;
extern ChocoboRacerState g_ChocoboRacers[NUM_CHOCOBO + 1];
extern s32 g_ChocoboFadeAlpha;
extern s32 g_ChocoboUnk759C;
extern s32 g_ChocoboSegCount;
extern s32 g_ChocoboUnk7478;
extern void* g_ChocoboSegments;
extern s32 g_ChocoboBonusFlag;
extern s32 g_ChocoboUnk74F8;
extern s32 g_ChocoboUnkF5124;
extern s32 g_ChocoboUnk7594;
extern POLY_FT4 g_ChocoboGaugeTemplateA;
extern POLY_FT4 g_ChocoboGaugeTemplateB;
extern ChocoboModelHolder g_ChocoboModelHolder;
extern ChocoboAkaoCmd g_ChocoboAkaoCmd;

u32 InputReadPadsRaw(void);
void srand(u32 seed);
void ChocoboLoadTextures(void);
void ChocoboLoadTrackData(s32 course, s32 bg);
void ChocoboInitModels(void* data, s32 course);
void ChocoboInitTrackProps(void);

void ChocoboRaceInit(void) {
    u32 pad;

    g_ChocoboTrackHolder.track = (ChocoboTrack*)0x80110000;
    g_ChocoboSegCount = g_ChocoboTrackHolder.track->count;
    g_ChocoboSegments = g_ChocoboTrackHolder.track->segments;
    g_ChocoboUnk7478 = 0;
    g_ChocoboFadeAlpha = 0xFF;
    g_ChocoboEventState.fadeSpeed = -0x10;
    g_ChocoboBonusFlag = ((Savemap.memory_bank_1[0] + (Savemap.memory_bank_1[1] * 256)) >= 1000) ? -1 : 0;
    g_ChocoboUnk759C = -1;
    pad = InputReadPadsRaw() >> 16;
    if ((pad & 0xF0) == 0xF0) {
        if (pad & 8) {
            Savemap.memory_bank_3[6] = 1;
        }
        if (pad & 2) {
            Savemap.memory_bank_3[6] = 2;
        }
    }
    if (Savemap.memory_bank_3[8]) {
        Savemap.memory_bank_3[9] = 0xFF;
    }
    g_ChocoboEventState.unk10 = (g_ChocoboTrackHolder.unk20 + 3) * 2;
    g_ChocoboTrackHolder.unk20 = Savemap.memory_bank_3[23];
    g_ChocoboPadState.unk8 = 0;
    g_ChocoboUnk74F8 = 0;
    g_ChocoboPadState.unkC = 0;
    g_ChocoboEventState.unkC = -1;
    g_ChocoboTrackHolder.unk14 = -1;
    if (Savemap.memory_bank_3[9]) {
        g_ChocoboModeFlags.unk0 = -1;
    } else {
        g_ChocoboModeFlags.unk0 = 0;
    }
    g_ChocoboEventState.unk0 = 0;
    g_ChocoboEventState.unk8 = 0;
    g_ChocoboModeFlags.unk1C = 0;
    g_ChocoboUnkF5124 = 1;
    g_ChocoboTrackHolder.unk10 = -1;
    g_ChocoboEventState.unk4 = 0;
    g_ChocoboUnk7594 = -1;
    g_ChocoboRacers[0].unk94 = 30;
    g_ChocoboPadState.unkC = 0;
}

void ChocoboInitMusic(void) {
    g_ChocoboAkaoCmd.opcode = 0x23;
    g_ChocoboAkaoCmd.params[0] = 0x40;
    g_ChocoboAkaoCmd.params[4] = 0;
    g_ChocoboAkaoCmd.params[3] = 0;
    g_ChocoboAkaoCmd.params[2] = 0;
    g_ChocoboAkaoCmd.params[1] = 0;
    AkaoExec();
    g_ChocoboAkaoCmd.opcode = 0xA0;
    g_ChocoboAkaoCmd.params[0] = 0x7F;
    AkaoExec();
    g_ChocoboAkaoCmd.opcode = 0xA1;
    g_ChocoboAkaoCmd.params[0] = 0x7F;
    AkaoExec();
    g_ChocoboAkaoCmd.opcode = 0xA2;
    g_ChocoboAkaoCmd.params[0] = 0x7F;
    AkaoExec();
    g_ChocoboAkaoCmd.opcode = 0xA3;
    g_ChocoboAkaoCmd.params[0] = 0x7F;
    AkaoExec();
}

void ChocoboInitO0(void) {
    s32 i;
    RECT rect;
    s32* ptr;

    rect = g_ChocoboClearRect;
    ptr = &g_ChocoboBssStart;
    while (ptr != &g_ChocoboBssEnd) {
        *ptr++ = 0;
    }
    SetGeomOffset(160, 120);
    SetGeomScreen(270);
    SetDispMask(1);
    SetDefDrawEnv(&g_ChocoboBuffers[0].draw, 0, 0, 320, 232);
    SetDefDrawEnv(&g_ChocoboBuffers[1].draw, 0, 240, 320, 232);
    g_ChocoboBuffers[1].draw.tpage = g_ChocoboBuffers[0].draw.tpage = GetTPage(0, 1, 0, 0);
    g_ChocoboBuffers[1].draw.isbg = g_ChocoboBuffers[0].draw.isbg = 0;
    SetDefDispEnv(&g_ChocoboBuffers[0].disp, 0, 240, 320, 232);
#if defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_FR) || defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
    g_ChocoboBuffers[0].disp.screen.y = 24;
#endif
    SetDefDispEnv(&g_ChocoboBuffers[1].disp, 0, 0, 320, 232);
#if defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_FR) || defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
    g_ChocoboBuffers[1].disp.screen.y = 24;
#endif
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
    for (i = 0; i < NUM_CHOCOBO; i++) {
        SetPolyF4(&g_ChocoboBuffers[0].unk1C6B0[i]);
        SetPolyF4(&g_ChocoboBuffers[1].unk1C6B0[i]);
        (g_ChocoboBuffers[0].unk1C6B0 + i)->r0 = (i & 2) ? 255 : 0;
        (g_ChocoboBuffers[0].unk1C6B0 + i)->g0 = (i & 4) ? 255 : 0;
        (g_ChocoboBuffers[0].unk1C6B0 + i)->b0 = (i & 1) ? 255 : 0;
        (g_ChocoboBuffers[1].unk1C6B0 + i)->r0 = (i & 2) ? 255 : 0;
        (g_ChocoboBuffers[1].unk1C6B0 + i)->g0 = (i & 4) ? 255 : 0;
        (g_ChocoboBuffers[1].unk1C6B0 + i)->b0 = (i & 1) ? 255 : 0;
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
