//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include "game.h"
#include "main/main_private.h"
#include "main/akao_private.h"
#include "main/cd.h"
#include "field/field_private.h"
#include "battle/battle.h"
#include "battle/battle_private.h"
#include "battle/battle_menu.h"

// The variables that the main program and the overlays share. They stay when an overlay is replaced.

// The game
u8 g_FieldDebugCurPage;
u16 g_ResultsExpFraction[NUM_PARTY];
u8 g_DebugActorFlags;
u8 g_WindowCount;
u8 g_FieldEventReinit;
u8 g_CurrentEntity;
Gpu g_BattlePolyPtr;
u8* g_FieldText;
u8 g_FieldCurrentOpcode;
FieldEntity* g_pFieldEntity;
u8 g_FieldModelCount;
FieldScriptHeader* g_FieldScripts;
FieldState* g_pFieldState;
u8 g_FieldDebugRedraw;
s16 g_BattleSceneId;
u8* g_FontWidths;
BattleMode g_BattleMode;
u16 g_FieldWaitCounter[MAX_ENTITIES][NUM_SCRIPT_PRIORITIES];
u16 g_SavedFieldScriptPC[MAX_ENTITIES][NUM_SCRIPT_PRIORITIES];
CdRequest g_CdRequest;
u8 g_FieldScriptSyncWaitEntity[MAX_ENTITIES][NUM_SCRIPT_PRIORITIES];
u32 g_ResultsExpCounted[NUM_PARTY];
FieldEntity g_FieldEntity[20];
u8 g_FieldModelAnimStatus[MAX_ENTITIES];
volatile s16 g_RenderBufferIndex;
u8 g_FieldMapVars[256];
volatile s16 g_PrevGameState;
u8 g_EntityToModel[MAX_ENTITIES];
u16 g_FieldScriptPC[MAX_ENTITIES];
u8 g_FieldModelAnimId[MAX_ENTITIES];
WindowData g_WindowData[NUM_WINDOWS];
u8 g_FieldScriptSyncState[MAX_ENTITIES][NUM_SCRIPT_PRIORITIES];
volatile s16 g_VSyncRenderMode;
u16 g_FieldPaletteBuffer[64][16];
s16 g_PlayerModelId;
s16 g_FieldCurrentMap;
FadePrims g_FadePrims[2];
u8 g_FieldScriptPriority[MAX_ENTITIES];
FieldState g_FieldState;
s32 g_ResultsExpGained[NUM_PARTY];
u8 g_ItemNames[512][10];
KernelBattleText g_KernelBattleText;
volatile s16 g_GameState;
s32 g_ResultsExpStart[NUM_PARTY];
SaveWork Savemap;
BattleRewards g_BattleRewards;

// Menus
u8 g_MenuPolyBuffers[2][0x2000];

// Battle
u16 g_BattleEndMode;
KernelData g_KernelData;

// Field
u8 g_FieldDebugMenuCursor;
u8 g_FieldDebugMenuFirstRow;
u8 g_FieldDebugErrorShown;
u8 g_FieldDebugRunMode;
s32 g_DebugStepCount;
u8 g_FieldDebugValueFlags;
u8 g_DebugCtrlPageOn;
s16 g_FieldFileSet;
s16 g_CameraScrollX;
s16 g_CameraScrollY;
FieldCamera* g_FieldCamera;
volatile s16 g_FadeLevel;
s16 g_CameraScrollCurrentStep;
s16 g_FieldBgSourceOffsetX;
s16 g_FieldBgSourceOffsetY;
s16 g_CameraScrollStartX;
s16 g_CameraScrollTargetX;
s16 g_CameraScrollStartY;
s16 g_CameraScrollTargetY;
volatile s16 g_VSyncFlag;
OT_TYPE g_FadeOT[2];
DRAWENV g_DrawEnvs[2];
DISPENV g_DispEnvs[2];
s32 g_CameraCenterX;
s32 g_CameraCenterY;
volatile s16 g_FadeType;
u8 g_FieldModelAnimEndFrame[MAX_ENTITIES];
u8 g_FieldSavedScriptIds[MAX_ENTITIES][NUM_SCRIPT_PRIORITIES];
u8 g_FieldTempVars[256];
s16 g_CameraScrollEnabled;
s16 g_CameraScrollNumSteps;
u8 g_FieldMemoryBank1[256];
u8 g_FieldMemoryBank2[256];

// Sound
u32 g_AkaoChannelMask;
u_long g_AkaoSpuMallocRec[10];
u8 g_AkaoWork[131072];
