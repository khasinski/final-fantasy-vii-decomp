//! PSYQ=4.0 CC1=2.7.2 O=0

#if !defined(RETAIL_JP) && !defined(RETAIL_USA) && !defined(RETAIL_PAL)
#include "chocobo_retail.h"
#include <libetc.h>

#if !defined(RETAIL_USA)
void ChocoboRaceInit(void) {
    u32 pad;

    g_ChocoboTrackHolder.track = (ChocoboTrack*)0x80110000;
    g_ChocoboSegCount = g_ChocoboTrackHolder.track->count;
    g_ChocoboSegments = g_ChocoboTrackHolder.track->segments;
    g_ChocoboCanSkip = 0;
    g_ChocoboFadeAlpha = 0xFF;
    g_ChocoboEventState.fadeSpeed = -0x10;
    g_ChocoboBonusFlag = ((Savemap.memory_bank_1[0] + (Savemap.memory_bank_1[1] * 256)) >= 1000) ? -1 : 0;
    g_ChocoboSnapCamera = -1;
    pad = InputReadPadsRaw() >> 16;
    if ((pad & (PAD_TRIANGLE | PAD_CROSS | PAD_SQUARE | PAD_CIRCLE)) ==
        (PAD_TRIANGLE | PAD_CROSS | PAD_SQUARE | PAD_CIRCLE)) {
        if (pad & PAD_R1) {
            Savemap.memory_bank_3[6] = 1;
        }
        if (pad & PAD_R2) {
            Savemap.memory_bank_3[6] = 2;
        }
    }
    if (Savemap.memory_bank_3[8]) {
        Savemap.memory_bank_3[9] = 0xFF;
    }
    g_ChocoboEventState.classDelay = (g_ChocoboTrackHolder.raceClass + 3) * 2;
    g_ChocoboTrackHolder.raceClass = Savemap.memory_bank_3[23];
    g_ChocoboPadState.frame = 0;
    g_ChocoboBetState = 0;
    g_ChocoboPadState.focusRacer = 0;
    g_ChocoboEventState.eventIndex = -1;
    g_ChocoboTrackHolder.eventRacer = -1;
    if (Savemap.memory_bank_3[9]) {
        g_ChocoboModeFlags.playerRacing = -1;
    } else {
        g_ChocoboModeFlags.playerRacing = 0;
    }
    g_ChocoboEventState.startFrame = 0;
    g_ChocoboEventState.finishFrames = 0;
    g_ChocoboModeFlags.raceStarted = 0;
    g_ChocoboRaceActive = 1;
    g_ChocoboTrackHolder.selectedRacer = -1;
    g_ChocoboEventState.eventFrame = 0;
    g_ChocoboFinishCameraRacer = -1;
    g_ChocoboRacers[0].countdown = 30;
    g_ChocoboPadState.focusRacer = 0;
}
#else
void ChocoboRaceInit(void);
#endif

void ChocoboInitMusic(void) {
    g_AkaoCmd.opcode = 0x23;
    g_AkaoCmd.params[0] = 0x40;
    g_AkaoCmd.params[4] = 0;
    g_AkaoCmd.params[3] = 0;
    g_AkaoCmd.params[2] = 0;
    g_AkaoCmd.params[1] = 0;
    AkaoExec();
    g_AkaoCmd.opcode = 0xA0;
    g_AkaoCmd.params[0] = 0x7F;
    AkaoExec();
    g_AkaoCmd.opcode = 0xA1;
    g_AkaoCmd.params[0] = 0x7F;
    AkaoExec();
    g_AkaoCmd.opcode = 0xA2;
    g_AkaoCmd.params[0] = 0x7F;
    AkaoExec();
    g_AkaoCmd.opcode = 0xA3;
    g_AkaoCmd.params[0] = 0x7F;
    AkaoExec();
}

void ChocoboInit(void) {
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
    ChocoboLoadMusic();
    ChocoboLoadTrackData(Savemap.memory_bank_3[7], Savemap.memory_bank_3[0x17]);
    g_ChocoboEventState.event = *g_ChocoboTrackHolder.track->events;
    if (g_ChocoboModeFlags.playerRacing) {
        g_ChocoboEventState.event.type = -1;
    }
    g_ChocoboEventState.event.type = -1;
    for (i = 0; i < NUM_CHOCOBO; i++) {
        SetPolyF4(&g_ChocoboBuffers[0].racerMarkers[i]);
        SetPolyF4(&g_ChocoboBuffers[1].racerMarkers[i]);
        (g_ChocoboBuffers[0].racerMarkers + i)->r0 = (i & 2) ? 255 : 0;
        (g_ChocoboBuffers[0].racerMarkers + i)->g0 = (i & 4) ? 255 : 0;
        (g_ChocoboBuffers[0].racerMarkers + i)->b0 = (i & 1) ? 255 : 0;
        (g_ChocoboBuffers[1].racerMarkers + i)->r0 = (i & 2) ? 255 : 0;
        (g_ChocoboBuffers[1].racerMarkers + i)->g0 = (i & 4) ? 255 : 0;
        (g_ChocoboBuffers[1].racerMarkers + i)->b0 = (i & 1) ? 255 : 0;
    }
    g_ChocoboBuffers[0].bg.x0 = g_ChocoboBuffers[0].bg.x2 = g_ChocoboBuffers[0].bg.y0 = g_ChocoboBuffers[0].bg.y1 = 0;
    g_ChocoboBuffers[0].bg.x1 = g_ChocoboBuffers[0].bg.x3 = 320;
    g_ChocoboBuffers[0].bg.y2 = g_ChocoboBuffers[0].bg.y3 = 232;
    SetPolyF4(&g_ChocoboBuffers[0].bg);
    SetSemiTrans(&g_ChocoboBuffers[0].bg, 1);
    g_ChocoboBuffers[1].bg = g_ChocoboBuffers[0].bg;

    g_ChocoboBuffers[0].gauge = g_ChocoboGaugeTemplateA;
    SetPolyFT4(&g_ChocoboBuffers[0].gauge);
    SetSemiTrans(&g_ChocoboBuffers[0].gauge, 1);
    g_ChocoboBuffers[0].gauge.clut = GetClut(576, 128);
    g_ChocoboBuffers[0].gauge.tpage = GetTPage(0, 0, 384, 0);
    g_ChocoboBuffers[1].gauge = g_ChocoboBuffers[0].gauge;

    g_ChocoboBuffers[0].gaugeFrame = g_ChocoboGaugeTemplateB;
    SetPolyFT4(&g_ChocoboBuffers[0].gaugeFrame);
    SetSemiTrans(&g_ChocoboBuffers[0].gaugeFrame, 1);
    g_ChocoboBuffers[0].gaugeFrame.clut = GetClut(576, 129);
    g_ChocoboBuffers[0].gaugeFrame.tpage = GetTPage(0, 0, 384, 0);
    g_ChocoboBuffers[1].gaugeFrame = g_ChocoboBuffers[0].gaugeFrame;

    SetPolyF4(&g_ChocoboBuffers[0].gaugeFill);
    g_ChocoboBuffers[0].gaugeFill.x0 = g_ChocoboBuffers[0].gaugeFill.x2 = 25;
    g_ChocoboBuffers[0].gaugeFill.x1 = g_ChocoboBuffers[0].gaugeFill.x3 = 30;
    g_ChocoboBuffers[0].gaugeFill.y2 = g_ChocoboBuffers[0].gaugeFill.y3 = 209;
    g_ChocoboBuffers[1].gaugeFill = g_ChocoboBuffers[0].gaugeFill;
    ChocoboInitModels(g_ChocoboModelTable.data, Savemap.memory_bank_3[7]);
    ChocoboInitTrackProps();
}
#endif
