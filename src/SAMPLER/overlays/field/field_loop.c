//! PSYQ=3.3 CC1=2.6.3

#include <game.h>
#include <libetc.h>
#include "field/field_private.h"

// Only written: when the drawing of a frame was waited for and when it was done, in scanlines
s32 g_ScanlineBeforeDrawSync;
s32 g_ScanlineAfterDrawSync;
volatile s16 g_FieldMoviePlaying;

void FieldMainLoop(void) {
    RECT screen = {0, 0, 320, 472};
    RECT top = {0, 0, 480, 8};
    RECT middle = {0, 232, 480, 8};
    RECT bottom = {0, 464, 480, 8};
    FieldRenderData* renderData;
    s32 i;
    s32 debugMode;
    s16 displayDelay;
    s16 debugKeyHeld;

    g_CameraCenterX = 160;
    g_CameraCenterY = 120;
    debugKeyHeld = 0;
    FieldModelLoadAndInit();
    debugMode = 0;
    FieldEntityInitPos();
    FieldBackgroundInitPackets(g_FieldRenderData[0].bg1, g_FieldRenderData[0].bgAnim, g_FieldRenderData[0].bgDm);
    FieldBackgroundInitPackets(g_FieldRenderData[1].bg1, g_FieldRenderData[1].bgAnim, g_FieldRenderData[1].bgDm);
    ClearImage(&screen, 0, 0, 0);
    g_FieldMoviePlaying = 0;
    g_FadeType = FFT_INV4_TO_FIELD_SUB;
    g_FadeLevel = 128;
    displayDelay = 1;
    while (1) {
        g_RenderBufferIndex++;
        g_RenderBufferIndex &= 1;
        g_FieldState.renderBuffer = g_RenderBufferIndex;
        renderData = &g_FieldRenderData[g_RenderBufferIndex];
        ClearOTagR(renderData->ot, LEN(renderData->ot));
        ClearOTagR(&renderData->otUi, 1);
        FieldCameraAssign();
        g_FieldKeyState = FieldButtonsUpdate(&g_CameraCenterX, &g_CameraCenterY);
        // steps through three modes that nothing uses
        if (g_FieldKeyState & PAD_SELECT) {
            if (!debugKeyHeld) {
                debugMode++;
                debugKeyHeld = 1;
                if (debugMode == 3) {
                    debugMode = 0;
                }
            }
        } else {
            debugKeyHeld = 0;
        }
        g_FieldState.currentMovieFrame = g_MovieFrameHeader->frameCount;
        FieldEventUpdate(&renderData->otUi);
        g_PlayerModelId = g_FieldState.pcModelId;
        FieldBGScrollInit();
        FieldBGScrollUpdate();
        if (g_FieldState.eventCmd == EVTCMD_GAME_OVER) {
            while (DrawSync(1)) {
            }
            return;
        }
        if (g_FieldState.eventCmd == EVTCMD_FIELD_MAP_CHANGE) {
            while (DrawSync(1)) {
            }
            return;
        }
        if (g_FieldState.eventCmd == EVTCMD_ENTERING_BATTLE) {
            g_FieldState.pcPosX = g_FieldEntity[g_PlayerModelId].PosX / 4096;
            g_FieldState.pcPosY = g_FieldEntity[g_PlayerModelId].PosY / 4096;
            g_FieldState.pcPosI = g_FieldEntity[g_PlayerModelId].PosI;
            while (DrawSync(1)) {
            }
            return;
        }
        FieldBGScrollInit();
        FieldBGUpdateDrawenv(renderData);
        for (i = 0; i < g_FieldModelData->modelCount; i++) {
            FieldEntityMovementUpdate(g_FieldKeyState, i);
        }
        if (g_FieldMoviePlaying == 0) {
            AddBackgroundToRender(renderData->ot, renderData->bg1, renderData->bgAnim, renderData->bgDm);
        }
        FieldModelUpdateAndRender(renderData);
        SysFadeUpdate();
        g_ScanlineBeforeDrawSync = VSync(1);
        while (DrawSync(1)) {
        }
        g_ScanlineAfterDrawSync = VSync(1);
        if (g_FieldMoviePlaying == 0) {
            SysCdromSetFrameVSyncs(2);
            VSync(2);
        } else {
            SysCdromSetFrameVSyncs(4);
            VSync(4);
        }
        if (displayDelay) {
            displayDelay--;
            if (!displayDelay) {
                SetDispMask(1);
            }
        }
        ResetGraph(1);
        PutDispEnv(&g_DispEnvs[g_RenderBufferIndex]);
        PutDrawEnv(&g_DrawEnvs[g_RenderBufferIndex]);
        if (g_FieldMoviePlaying == 0) {
            ClearImage(&g_DrawEnvs[g_RenderBufferIndex].clip, 0, 0, 0);
        } else {
            ClearImage(&top, 0, 0, 0);
            ClearImage(&middle, 0, 0, 0);
            ClearImage(&bottom, 0, 0, 0);
        }
        g_CurrentDispEnv = &g_DispEnvs[g_RenderBufferIndex];
        g_CurrentDrawEnv = &g_DrawEnvs[g_RenderBufferIndex];
        FieldUpdateMovieStream();
        if (!g_FieldState.mapDisplayDisabled) {
            DrawOTag(&renderData->ot[LEN(renderData->ot) - 1]);
            DrawOTag(&renderData->otSceneDrenv);
            if (g_FadeType != FFT_INSTANT) {
                DrawOTag(&g_FadeOT[g_RenderBufferIndex]);
            }
        }
        DrawOTag(&renderData->otUi);
    }
}
