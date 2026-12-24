//! PSYQ=3.3 CC1=2.6.3

#include <game.h>
#include <libetc.h>
#include "field/field_private.h"
#include "disc_files.h"

// Textures of the eyes and mouths, shared by all maps.
#define FACE_TEXTURES_SECTOR 0xE49
#define FACE_TEXTURES_SIZE 0x1925

s32 g_FieldFileInfo[120] = {
    DISC_FILE(NARITA_MD1STIN_MIM),
    DISC_FILE(NARITA_MD1STIN_ATE),
    DISC_FILE(NARITA_MD1STIN_MAP),
    DISC_FILE(NARITA_MD1STIN_CA),
    DISC_FILE(NARITA_MD1STIN_ID),
    DISC_FILE(NARITA_MD1STIN_BSC),
    DISC_FILE(NARITA_MD1_1_MIM),
    DISC_FILE(NARITA_MD1_1_ATE),
    DISC_FILE(NARITA_MD1_1_MAP),
    DISC_FILE(NARITA_MD1_1_CA),
    DISC_FILE(NARITA_MD1_1_ID),
    DISC_FILE(NARITA_MD1_1_BSC),
    DISC_FILE(NARITA_MD1_2_MIM),
    DISC_FILE(NARITA_MD1_2_ATE),
    DISC_FILE(NARITA_MD1_2_MAP),
    DISC_FILE(NARITA_MD1_2_CA),
    DISC_FILE(NARITA_MD1_2_ID),
    DISC_FILE(NARITA_MD1_2_BSC),
    DISC_FILE(NARITA_NRTHMK_MIM),
    DISC_FILE(NARITA_NRTHMK_ATE),
    DISC_FILE(NARITA_NRTHMK_MAP),
    DISC_FILE(NARITA_NRTHMK_CA),
    DISC_FILE(NARITA_NRTHMK_ID),
    DISC_FILE(NARITA_NRTHMK_BSC),
    DISC_FILE(NARITA_NMKIN_1_MIM),
    DISC_FILE(NARITA_NMKIN_1_ATE),
    DISC_FILE(NARITA_NMKIN_1_MAP),
    DISC_FILE(NARITA_NMKIN_1_CA),
    DISC_FILE(NARITA_NMKIN_1_ID),
    DISC_FILE(NARITA_NMKIN_1_BSC),
    DISC_FILE(NARITA_ELEVTR1_MIM),
    DISC_FILE(NARITA_ELEVTR1_ATE),
    DISC_FILE(NARITA_ELEVTR1_MAP),
    DISC_FILE(NARITA_ELEVTR1_CA),
    DISC_FILE(NARITA_ELEVTR1_ID),
    DISC_FILE(NARITA_ELEVTR1_BSC),
    DISC_FILE(NARITA_NMKIN_2_MIM),
    DISC_FILE(NARITA_NMKIN_2_ATE),
    DISC_FILE(NARITA_NMKIN_2_MAP),
    DISC_FILE(NARITA_NMKIN_2_CA),
    DISC_FILE(NARITA_NMKIN_2_ID),
    DISC_FILE(NARITA_NMKIN_2_BSC),
    DISC_FILE(NARITA_NMKIN_3_MIM),
    DISC_FILE(NARITA_NMKIN_3_ATE),
    DISC_FILE(NARITA_NMKIN_3_MAP),
    DISC_FILE(NARITA_NMKIN_3_CA),
    DISC_FILE(NARITA_NMKIN_3_ID),
    DISC_FILE(NARITA_NMKIN_3_BSC),
    DISC_FILE(NARITA_NMKIN_4_MIM),
    DISC_FILE(NARITA_NMKIN_4_ATE),
    DISC_FILE(NARITA_NMKIN_4_MAP),
    DISC_FILE(NARITA_NMKIN_4_CA),
    DISC_FILE(NARITA_NMKIN_4_ID),
    DISC_FILE(NARITA_NMKIN_4_BSC),
    DISC_FILE(NARITA_NMKIN_5_MIM),
    DISC_FILE(NARITA_NMKIN_5_ATE),
    DISC_FILE(NARITA_NMKIN_5_MAP),
    DISC_FILE(NARITA_NMKIN_5_CA),
    DISC_FILE(NARITA_NMKIN_5_ID),
    DISC_FILE(NARITA_NMKIN_5_BSC),
};
FieldMapInfo g_FieldMapInfo[10] = {
    {0, {-256, -256, 256, 256}, 124, 0},
    {1, {-256, -256, 256, 256}, 124, 0},
    {2, {-256, -256, 256, 256}, 124, 0},
    {3, {-256, -256, 256, 256}, 128, 0},
    {4, {-317, -200, 317, 200}, 160, 0},
    {5, {-256, -256, 256, 256}, 128, 0},
    {6, {-256, -256, 256, 256}, 156, 0},
    {7, {-256, -256, 256, 256}, 128, 0},
    {8, {-256, -256, 256, 256}, 96, 0},
    {9, {-256, -256, 256, 256}, 0, 0},
};
s32 g_FieldDebugWork[5];
FieldDebugPage g_FieldDebugPages[NUM_DEBUG_PAGES];
SPRT_8 g_FieldDebugChars[2][416];
LINE_F3 g_FieldDebugLines[2][24];
DR_MODE g_FieldDebugModes[2][6];
OT_TYPE g_FieldDebugOt[2][7];
s32 g_FieldDebugFlag;
char g_DebugText[32];
SVECTOR* g_WalkmeshTriangles;
char g_DebugMessageBuffer[32];

void FieldMain(void) {
    SetDefDrawEnv(&g_DrawEnvs[0], 0, 8, 320, 224);
    SetDefDrawEnv(&g_DrawEnvs[1], 0, 240, 320, 224);
    SetDefDispEnv(&g_DispEnvs[0], 0, 232, 320, 240);
    SetDefDispEnv(&g_DispEnvs[1], 0, 0, 320, 240);
    g_DrawEnvs[0].dtd = 1;
    g_DrawEnvs[1].dtd = 1;
    ClearOTagR(&g_FieldRenderData[0].otSceneDrenv, 1);
    ClearOTagR(&g_FieldRenderData[1].otSceneDrenv, 1);
    SetDrawEnv(&g_FieldRenderData[0].sceneDrenv, &g_DrawEnvs[0]);
    SetDrawEnv(&g_FieldRenderData[1].sceneDrenv, &g_DrawEnvs[1]);
    addPrim(&g_FieldRenderData[0].otSceneDrenv, &g_FieldRenderData[0].sceneDrenv);
    addPrim(&g_FieldRenderData[1].otSceneDrenv, &g_FieldRenderData[1].sceneDrenv);
    SysFadeInitPoly();
    if (g_PrevGameState != GAMESTATE_BATTLE) {
        FieldInitCurrentMap();
    }
    g_FadeType = FFT_INSTANT;
    while (1) {
        FieldSelectFileSet();
        if (g_PrevGameState != GAMESTATE_BATTLE) {
            g_CameraScrollEnabled = 0;
            g_CameraScrollX = 0;
            g_CameraScrollY = 0;
        }
        if (g_PrevGameState == GAMESTATE_FIELD) {
            g_FadeType = FFT_SYS_FADE_TO_BLACK_FIELD_CHANGE;
            g_FadeLevel = 0;
            g_VSyncFlag = 0;
            g_VSyncRenderMode = VSYNC_RENDER_FIELD;
        }
        SysCdromStartLoadLzs(FIELD_FILE_SECTOR(g_FieldFileSet, FILE_MIM), FIELD_FILE_SIZE(g_FieldFileSet, FILE_MIM),
                             FIELD_MIM, NULL);
        while (SystemCdromReadChain()) {
        }
        SysCdromStartLoadLzs(FIELD_FILE_SECTOR(g_FieldFileSet, FILE_SCRIPTS),
                             FIELD_FILE_SIZE(g_FieldFileSet, FILE_SCRIPTS), (u_long*)FIELD_SCRIPTS, NULL);
        while (SystemCdromReadChain()) {
        }
        SysCdromStartLoadLzs(FIELD_FILE_SECTOR(g_FieldFileSet, FILE_TILEMAP),
                             FIELD_FILE_SIZE(g_FieldFileSet, FILE_TILEMAP), (u_long*)FIELD_TILEMAP, NULL);
        if (g_PrevGameState != GAMESTATE_BATTLE) {
            FieldEventInit(&g_FieldState, g_FieldEntity, FIELD_SCRIPTS);
            g_FieldEntity[g_PlayerModelId].Dir = g_FieldState.pcDirection;
        } else {
            g_FieldState.eventCmdState = EVTCMDST_DONE;
        }
        while (SystemCdromReadChain()) {
        }
        SysCdromStartLoadLzs(FIELD_FILE_SECTOR(g_FieldFileSet, FILE_CAMERA),
                             FIELD_FILE_SIZE(g_FieldFileSet, FILE_CAMERA), (u_long*)FIELD_CAMERA, NULL);
        while (SystemCdromReadChain()) {
        }
        SysCdromStartLoadLzs(FIELD_FILE_SECTOR(g_FieldFileSet, FILE_WALKMESH),
                             FIELD_FILE_SIZE(g_FieldFileSet, FILE_WALKMESH), (u_long*)FIELD_WALKMESH, NULL);
        while (SystemCdromReadChain()) {
        }
        SysCdromStartLoadLzs(FIELD_FILE_SECTOR(g_FieldFileSet, FILE_MODELS),
                             FIELD_FILE_SIZE(g_FieldFileSet, FILE_MODELS), (u_long*)FIELD_MODELS, NULL);
        while (SystemCdromReadChain()) {
        }
        SysCdromStartLoadLzs(FACE_TEXTURES_SECTOR, FACE_TEXTURES_SIZE, (u_long*)FIELD_FACE_TEXTURES, NULL);
        while (SystemCdromReadChain()) {
        }
        if (g_PrevGameState == GAMESTATE_BATTLE) {
            do {
            } while (g_VSyncRenderMode);
        } else {
            g_VSyncRenderMode = VSYNC_RENDER_NONE;
        }
        FieldLoadMimToVram(0, FIELD_MIM);
        FieldMainLoop();
        g_PrevGameState = GAMESTATE_FIELD;
        if (g_FieldState.eventCmd == EVTCMD_GAME_OVER) {
            break;
        }
        if (g_FieldState.eventCmd == EVTCMD_FIELD_MAP_CHANGE) {
            g_FieldCurrentMap = g_FieldState.eventCmdParam;
        }
        if (g_FieldState.eventCmd == EVTCMD_ENTERING_BATTLE) {
            break;
        }
    }
    VSync(0);
}

// Goes on with the fade while the next map is loaded.
void FieldDrawFade(void) {
    if (g_FadeType) {
        SysFadeUpdate();
        PutDispEnv(&g_DispEnvs[g_RenderBufferIndex]);
        PutDrawEnv(&g_DrawEnvs[(g_RenderBufferIndex + 1) & 1]);
        DrawOTag(&g_FieldRenderData[(g_RenderBufferIndex + 1) & 1].otSceneDrenv);
        DrawOTag(&g_FadeOT[g_RenderBufferIndex]);
    }
}

void FieldInitCurrentMap(void) { g_FieldCurrentMap = 0; }

void FieldSelectFileSet(void) { g_FieldFileSet = g_FieldMapInfo[g_FieldCurrentMap].fileSet; }
