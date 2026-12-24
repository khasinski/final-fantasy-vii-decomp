//! PSYQ=3.3 CC1=2.6.3 COMM=true

#include <game.h>
#include <libetc.h>
#include "field/field_private.h"

#define SOFT_RESET_BUTTONS (PAD_START | PAD_SELECT | PAD_R1 | PAD_R2 | PAD_L1 | PAD_L2)

static u32 FieldButtonsUpdate(s16* scrollX, s16* scrollY);

// The place and size of the palette, the texture pages and the scanlines are only written.
u_long* g_MimPaletteData;
u32 g_MimPaletteBlockSize;
u16 g_MimPaletteX;
u16 g_MimPaletteY;
u16 g_MimPaletteWidth;
u16 g_MimPaletteHeight;
u_long* g_MimImage1Data;
u32 g_MimImage1BlockSize;
s16 g_MimImage1X;
s16 g_MimImage1Y;
u16 g_MimImage1Width;
u16 g_MimImage1Height;
u16 g_MimImage1TPage;
u_long* g_MimImage2Data;
u32 g_MimImage2BlockSize;
s16 g_MimImage2X;
s16 g_MimImage2Y;
u16 g_MimImage2Width;
u16 g_MimImage2Height;
u16 g_MimImage2TPage;
s16 g_FieldMovieJustEnded;
u32 g_FieldKeyState;
s32 g_ScanlineBeforeDrawSync;
s32 g_ScanlineAfterDrawSync;

// Returns nothing, but the code matches only if it is declared to.
s32 FieldMainLoop(void) {
#ifndef RETAIL
    u8 unused[0x100]; // the stack frame of the demo has room for it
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
    if (g_PrevGameState != GAMESTATE_MENU && g_PrevGameState != GAMESTATE_MENU_COMMAND) {
        FieldModelLoadAndInit();
    }
    g_WalkmeshTriangles = (SVECTOR*)(*g_FieldWalkmeshP)->data;
    g_WalkmeshAccesses = (FieldWalkmeshAccess*)(g_WalkmeshTriangles + (*g_FieldWalkmeshP)->triangleCount * 3);
    if (g_PrevGameState != GAMESTATE_MENU && g_PrevGameState != GAMESTATE_BATTLE &&
        g_PrevGameState != GAMESTATE_MENU_COMMAND) {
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
    g_FieldPreloadState = PRELOAD_NONE;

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
#if defined(RETAIL) || defined(RETAIL_JP)
        if ((g_FieldState.activeKeysRaw & SOFT_RESET_BUTTONS) == SOFT_RESET_BUTTONS) {
            g_FieldState.eventCmd = EVTCMD_TITLE_SCREEN;
            SysMovieAbortPlay();
            StopFieldMapPreload();
            return;
        }
#endif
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
            g_GameState = GAMESTATE_MENU_COMMAND;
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
#if defined(RETAIL) || defined(RETAIL_JP)
        if ((g_FieldKeyState & PAD_TRIANGLE) && !g_FieldState.menuDisabled && !g_FieldMoviePlayed &&
            !g_FieldMovieJustStarted) {
            g_GameState = GAMESTATE_MENU;
            g_FieldState.eventCmd = EVTCMD_PARTY_MENU;
            g_FieldState.eventCmdParam = 0;
            StopFieldMapPreload();
            return;
        }
#endif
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
        FieldModelsUpdateAndRender(renderData);
        FieldRainUpdate();
        FieldRainAddToRender(renderData->ot, renderData->rain, &g_FieldCamera->lookAt, &renderData->rainDm);
#ifdef RETAIL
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
            DrawOTag(&renderData->ot[LEN(renderData->ot) - 1]);
            DrawOTag(&renderData->otFadeDrenv);
            if (g_FieldState.fadeType != FFT_INSTANT) {
                DrawOTag(&g_FadeOT[g_RenderBufferIndex]);
            }
        }
        DrawOTag(&renderData->otUi);
    }
}

void FieldLoadMimToVram(s32 unused1, void* mimData) {
    RECT rect;
    u8 unused[40]; // room in the stack frame
    u_long* data = mimData;

    g_MimPaletteBlockSize = *data++;
    g_MimPaletteX = *data;
    g_MimPaletteY = *data++ >> 16;
    g_MimPaletteWidth = *data;
    g_MimPaletteHeight = *data++ >> 16;
    g_MimPaletteData = data;
    data += g_MimPaletteBlockSize / 4 - 3;

    g_MimImage1BlockSize = *data++;
    g_MimImage1X = *data;
    g_MimImage1Y = *data++ >> 16;
    g_MimImage1Width = *(u16*)data * 2;
    g_MimImage1Height = *data++ >> 16;
    g_MimImage1Data = data;
    data += g_MimImage1BlockSize / 4 - 3;

    g_MimImage2BlockSize = *data++;
    g_MimImage2X = *data;
    g_MimImage2Y = *data++ >> 16;
    g_MimImage2Width = *(u16*)data * 2;
    g_MimImage2Height = *data++ >> 16;
    g_MimImage2Data = data;

    setRECT(&rect, 0, 480, 256, 16);
    DrawSync(0);
    LoadImage(&rect, g_MimPaletteData);
    DrawSync(0);
    g_MimImage1TPage =
        LoadTPage(g_MimImage1Data, 1, 0, g_MimImage1X, g_MimImage1Y, g_MimImage1Width, g_MimImage1Height);
    if (g_MimImage2BlockSize) {
        DrawSync(0);
        g_MimImage2TPage =
            LoadTPage(g_MimImage2Data, 1, 0, g_MimImage2X, g_MimImage2Y, g_MimImage2Width, g_MimImage2Height);
    }
    DrawSync(0);
}

static u32 FieldButtonsUpdate(s16* scrollX, s16* scrollY) {
    FieldState* state = &g_FieldState;

    g_FieldKeyState = InputReadPadsRaw();
    state->activeKeysPrevRaw = state->activeKeysRaw;
    state->activeKeysRaw = g_FieldKeyState;
    state->pressedKeysRaw = (g_FieldKeyState ^ state->activeKeysPrevRaw) & g_FieldKeyState;
    state->releasedKeysRaw = (g_FieldKeyState ^ state->activeKeysPrevRaw) & ~g_FieldKeyState;

    g_FieldKeyState = InputReadPads();
    state->activeKeysPrev = state->activeKeys;
    state->activeKeys = g_FieldKeyState;
    state->pressedKeys = (g_FieldKeyState ^ state->activeKeysPrev) & g_FieldKeyState;
    state->releasedKeys = (g_FieldKeyState ^ state->activeKeysPrev) & ~g_FieldKeyState;

    return g_FieldKeyState;
}
