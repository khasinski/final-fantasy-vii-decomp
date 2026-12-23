//! PSYQ=3.3 CC1=2.6.3 COMM=true
#ifdef RETAIL_JP
// The original version still lacks the arrows over the exits.
#include "../../PREVIEWS/overlays/field/field_loop.c"
#else
#include <libetc.h>
#include "field_retail.h"

// The main loop of the field. Unlike the demos it has the menu, the soft reset and, since the
// international release, the arrows over the exits.

#define SOFT_RESET_KEYS (PAD_L1 | PAD_L2 | PAD_R1 | PAD_R2 | PAD_SELECT | PAD_START)

extern s32 g_ScanlineBeforeDrawSync;
extern s32 g_ScanlineAfterDrawSync;

u32 FieldButtonsUpdate(s16* scrollX, s16* scrollY);

s32 FieldMainLoop(void) {
#ifdef RETAIL_JP
    u8 unused[0x100];
#endif
    RECT wideTop = {0, 0, 480, 8};
    RECT wideMiddle = {0, 232, 480, 8};
    RECT wideBottom = {0, 464, 480, 8};
    RECT top = {0, 0, 320, 8};
    RECT middle = {0, 232, 320, 8};
    RECT bottom = {0, 464, 320, 8};
    s16 displayDelay;
    FieldRenderData* renderData;

    g_CameraCenterX = 160;
    g_CameraCenterY = 120;
    if (g_PrevGameState != GAMESTATE_MENU && g_PrevGameState != GAMESTATE_MENU_COMMANND) {
        FieldModelLoadAndInit();
    }
    g_WalkmeshTriangles = (SVECTOR*)(*g_FieldWalkmeshP)->data;
    g_WalkmeshAccesses = (FieldWalkmeshAccess*)(g_WalkmeshTriangles + (*g_FieldWalkmeshP)->triangleCount * 3);
    if (g_PrevGameState != GAMESTATE_MENU && g_PrevGameState != GAMESTATE_BATTLE &&
        g_PrevGameState != GAMESTATE_MENU_COMMANND) {
        FieldEntityInitPos();
    }
    FieldBackgroundInitPackets(g_FieldRenderData[0].bg1, g_FieldRenderData[0].bg2, g_FieldRenderData[0].bgAnim,
                               g_FieldRenderData[0].bgDm);
    FieldBackgroundInitPackets(g_FieldRenderData[1].bg1, g_FieldRenderData[1].bg2, g_FieldRenderData[1].bgAnim,
                               g_FieldRenderData[1].bgDm);
    FieldRainInit(&g_FieldRenderData[0]);
    FieldRainInit(&g_FieldRenderData[1]);
    displayDelay = 1;
    g_FieldMovieJustStarted = 0;
    g_FieldMovieJustEnded = 0;
    g_FieldMoviePlayed = 0;
    g_PlayerSlipDisabled = 0;
    g_IsFieldLoading = 0;

    while (1) {
        if (!displayDelay) {
            g_RenderBufferIndex++;
        }
        g_RenderBufferIndex &= 1;
        g_FieldState.renderBuffer = g_RenderBufferIndex;
        renderData = &g_FieldRenderData[g_RenderBufferIndex];
        ClearOTagR(renderData->ot, LEN(renderData->ot));
        ClearOTagR(&renderData->otUi, 1);
        FieldCameraAssign();
        g_FieldKeyState = FieldButtonsUpdate(&g_CameraScrollX, &g_CameraScrollY);
        g_FieldState.currentMovieFrame = g_MovieFrameHeader->frameCount;
        FieldEventUpdate(&renderData->otUi);
        g_PlayerModelId = g_FieldState.pcModelId;
        FieldBGScrollInit();
        FieldBGScrollUpdate();
        FieldBGShakeUpdate(&g_FieldState.shakeX);
        FieldBGShakeUpdate(&g_FieldState.shakeY);
        FieldBGUpdateDrawenv(renderData);
        PreloadNextFieldMap(&g_FieldEntity[g_PlayerModelId], g_FieldTriggers->gateways);
        if ((g_FieldState.activeKeysRaw & SOFT_RESET_KEYS) == SOFT_RESET_KEYS) {
            g_FieldState.eventCmd = EVTCMD_TITLE_SCREEN;
            SysMovieAbortPlay();
            StopFieldMapPreload();
            return;
        }
        if (g_FieldState.eventCmd == EVTCMD_FIELD_MAP_CHANGE) {
            break;
        }
        if (g_FieldState.eventCmd == EVTCMD_LOAD_MINIGAME) {
            StopFieldMapPreload();
            return;
        }
        if (g_FieldState.eventCmd == EVTCMD_CD_CHANGE) {
            StopFieldMapPreload();
            g_GameState = GAMESTATE_CHANGE_DISK;
            return;
        }
        if (g_FieldState.eventCmd == EVTCMD_LOAD_INSTR2) {
            g_GameState = GAMESTATE_LOAD_INSTR2;
            StopFieldMapPreload();
            return;
        }
        if (g_FieldState.eventCmd == EVTCMD_YUFFIE_STEALS_MATERIA ||
            g_FieldState.eventCmd == EVTCMD_YUFFIE_RETURNS_MATERIA ||
            g_FieldState.eventCmd == EVTCMD_REMOVE_CHARS_MATERIA_ACCESSORY ||
            g_FieldState.eventCmd == EVTCMD_SCALE_PARTY_HP || g_FieldState.eventCmd == EVTCMD_MASTER_MATERIA_CHECK ||
            g_FieldState.eventCmd == EVTCMD_ADD_MASTER_MATERIA ||
            g_FieldState.eventCmd == EVTCMD_JENOVA_SYNTH_COPY_LEVELS) {
            g_GameState = GAMESTATE_MENU_COMMANND;
            StopFieldMapPreload();
            return;
        }
        if (g_FieldState.eventCmd == EVTCMD_CHAR_NAME_ENTRY || g_FieldState.eventCmd == EVTCMD_PARTY_SELECT ||
            g_FieldState.eventCmd == EVTCMD_PARTY_MENU || g_FieldState.eventCmd == EVTCMD_SAVE_SCREEN ||
            g_FieldState.eventCmd == EVTCMD_SHOP || g_FieldState.eventCmd == EVTCMD_BACKUP_MATERIA ||
            g_FieldState.eventCmd == EVTCMD_RESTORE_MATERIA) {
            g_GameState = GAMESTATE_MENU;
            StopFieldMapPreload();
            return;
        }
        if ((g_FieldKeyState & PAD_TRIANGLE) && !g_FieldState.menuDisabled && !g_FieldMoviePlayed &&
            !g_FieldMovieJustStarted) {
            g_GameState = GAMESTATE_MENU;
            g_FieldState.eventCmd = EVTCMD_PARTY_MENU;
            g_FieldState.eventCmdParam = 0;
            StopFieldMapPreload();
            return;
        }
        if (g_FieldState.eventCmd == EVTCMD_PLAY_ENDING_FMV || g_FieldState.eventCmd == EVTCMD_GAME_OVER) {
            StopFieldMapPreload();
            return;
        }
        if (g_FieldState.eventCmd == EVTCMD_ENTERING_BATTLE) {
            g_FieldState.pcPosX = g_FieldEntity[g_PlayerModelId].PosX / 4096;
            g_FieldState.pcPosY = g_FieldEntity[g_PlayerModelId].PosY / 4096;
            g_FieldState.pcPosI = g_FieldEntity[g_PlayerModelId].PosI;
            g_GameState = GAMESTATE_BATTLE;
            StopFieldMapPreload();
            return;
        }
        FieldEntityMovementUpdate(g_FieldKeyState);
        FieldEntityLineInteract(&g_FieldEntity[g_PlayerModelId], g_FieldLines);
        FieldEntityCheckTalk();
        if (!g_FieldMovieJustStarted || g_MovieDrawBackground == 1) {
            AddBackgroundToRender(renderData);
        }
        HandleKawaiDataInModel(renderData);
        FieldRainUpdate();
        FieldRainAddToRender(renderData->ot, renderData->rain, &g_FieldCamera->lookAt, &renderData->rainDm);
#ifndef RETAIL_JP
        FieldArrowsAddToRender(renderData, &g_FieldCamera->lookAt, g_FieldTriggers->gateways);
#endif
        SysFadeUpdate();
        g_ScanlineBeforeDrawSync = VSync(1);
        while (DrawSync(1)) {
        }
        g_ScanlineAfterDrawSync = VSync(1);
        VSync(g_FieldMovieJustStarted && g_MovieFromMemory != 1 ? 3 : 2);
        if (displayDelay) {
            if (!--displayDelay) {
                SetDispMask(1);
            }
        }
        ResetGraph(1);
        if (!g_FieldMovieJustStarted) {
            if (!g_FieldMovieJustEnded) {
                g_DispEnvs[g_RenderBufferIndex].isrgb24 = 0;
            } else {
                g_FieldMovieJustEnded = 0;
            }
        }
        PutDispEnv(&g_DispEnvs[g_RenderBufferIndex]);
        PutDrawEnv(&g_DrawEnvs[g_RenderBufferIndex]);
        if (!g_FieldMovieJustStarted) {
            ClearImage(&g_DrawEnvs[g_RenderBufferIndex].clip, 0, 0, 0);
        } else if (!g_DispEnvs[g_RenderBufferIndex].isrgb24) {
            ClearImage(&top, 0, 0, 0);
            ClearImage(&middle, 0, 0, 0);
            ClearImage(&bottom, 0, 0, 0);
        } else {
            ClearImage(&wideTop, 0, 0, 0);
            ClearImage(&wideMiddle, 0, 0, 0);
            ClearImage(&wideBottom, 0, 0, 0);
        }
        g_CurrentDispEnv = &g_DispEnvs[g_RenderBufferIndex];
        g_CurrentDrawEnv = &g_SceneDrawEnvs[g_RenderBufferIndex];
        FieldUpdateMovieStream();
        if (!g_FieldState.mpdspSet) {
            DrawOTag(&renderData->otSceneDrenv);
            DrawOTag(&renderData->ot[4095]);
            DrawOTag(&renderData->otFadeDrenv);
            if (g_FieldState.fadeType != FFT_INSTANT) {
                DrawOTag(&g_FadeOT[g_RenderBufferIndex]);
            }
        }
        DrawOTag(&renderData->otUi);
    }
}
#endif
