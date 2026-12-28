//! PSYQ=3.3 CC1=2.6.3 G=8

#include <game.h>
#include <libetc.h>
#include "field/field_private.h"
#include "field/field_opcodes.h"

// Versions of the event files that this program runs
#define EVENT_DATA_VERSION 1
#define EVENT_VERSION 3

#define OPCODES_PER_UPDATE 8 // that an entity runs at most before it is the turn of the next one

static void FieldEventOpcodeCycle(void);
static void FieldInitDefaultValues(void);
static void FieldEventRunInit(void);

s32 (*g_FieldOpcodes[256])(void) = {
    OpcodeFuncRet, OpcodeFuncReq, OpcodeFuncReq, OpcodeFuncReq, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncSkip, OpcodeFuncLskip, OpcodeFuncBack, OpcodeFuncLback, OpcodeFuncIf,
    OpcodeFuncBad, OpcodeFuncIf2, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncBad, OpcodeFuncWait, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncKey,
    OpcodeFuncKey, OpcodeFuncKey, OpcodeFuncUc, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncBad, OpcodeFuncMes, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncWsize, OpcodeFuncWmove, OpcodeFuncWmode, OpcodeFuncWrest,
    OpcodeFuncWclse, OpcodeFuncWrow, OpcodeFuncWvset, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncMjump, OpcodeFuncScrlo,
    OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncScr2d, OpcodeFuncScrcc, OpcodeFuncScr2dc, OpcodeFuncScrlw,
    OpcodeFuncScr2dl, OpcodeFuncMpdsp, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncBad, OpcodeFuncBatle, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncSet, OpcodeFuncSet2, OpcodeFuncBiton, OpcodeFuncBitof,
    OpcodeFuncBitxr, OpcodeFuncPlus, OpcodeFuncPlus2, OpcodeFuncMinus, OpcodeFuncMins2, OpcodeFuncMul,
    OpcodeFuncMul2, OpcodeFuncDiv, OpcodeFuncDiv2, OpcodeFuncRemai, OpcodeFuncRema2, OpcodeFuncAnd, OpcodeFuncAnd2,
    OpcodeFuncOr, OpcodeFuncOr2, OpcodeFuncXor, OpcodeFuncXor2, OpcodeFuncInc, OpcodeFuncInc2, OpcodeFuncDec,
    OpcodeFuncDec2, OpcodeFuncRandm, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncChar, OpcodeFuncDfanm, OpcodeFuncAnime, OpcodeFuncShow, OpcodeFuncXyzi,
    OpcodeFuncXyi, OpcodeFuncXyz, OpcodeFuncMove, OpcodeFuncBad, OpcodeFuncMova, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncFmove, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncMsped, OpcodeFuncDir,
    OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncTura, OpcodeFuncBad, OpcodeFuncGetaxy, OpcodeFuncGetai, OpcodeFuncAnimEx,
    OpcodeFuncCanim, OpcodeFuncCanmEx, OpcodeFuncAsped, OpcodeFuncBad, OpcodeFuncCc, OpcodeFuncJump, OpcodeFuncAxyzi,
    OpcodeFuncLader, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBgon, OpcodeFuncBgoff, OpcodeFuncBgrol, OpcodeFuncBgrol2,
    OpcodeFuncBgclr, OpcodeFuncStpal, OpcodeFuncLdpal, OpcodeFuncCppal, OpcodeFuncRtpal, OpcodeFuncAdpal,
    OpcodeFuncMppal, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncMusic,
    OpcodeFuncSe, OpcodeFuncAkao, OpcodeFuncMusvt, OpcodeFuncMusvm, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncPmvie, OpcodeFuncMovie, OpcodeFuncMvief, OpcodeFuncMvcam, OpcodeFuncBad, OpcodeFuncBad, OpcodeFuncBad,
    OpcodeFuncGmovr,
};
char g_FieldDebugDigits[] = {
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F',
};
// Not used
char g_FieldDebugLowerDigits[] = {
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f',
};
u8* g_FieldFaceTextureData = NULL;
u8* g_FieldScratchPad = (u8*)getScratchAddr(0); // not used
u8 g_DebugActorTraced[MAX_ENTITIES];
u8 g_FieldEventWork[52]; // not used

void FieldEventInit(FieldState* fieldState, FieldEntity* fieldEntities, FieldScriptHeader* fieldScripts) {
    g_FieldStatePtr = fieldState;
    g_FieldEntityPtr = fieldEntities;
    g_FieldScripts = fieldScripts;
    g_FieldDebugErrorShown = 0;
    g_FieldEventReinit = 1;
    g_DebugCtrlPageOn = 0;
    FieldDebugInitBuffers();
    if (fieldScripts->eventDataVersion < EVENT_DATA_VERSION) {
        FieldEventDebugError("old Event data!");
    } else if (fieldScripts->eventDataVersion > EVENT_DATA_VERSION || fieldScripts->eventVersion > EVENT_VERSION) {
        FieldEventDebugError("old Event program!");
    } else if (fieldScripts->eventVersion < EVENT_VERSION) {
        FieldEventDebugError("old Event version!");
    } else {
        DialogResetAll();
        FieldDebugScriptsStub(fieldScripts);
        InitFieldDebugPages();
        g_FieldStatePtr->eventCmd = EVTCMD_NONE;
        g_FieldStatePtr->eventCmdParam = 0;
        g_FieldStatePtr->eventCmdState = EVTCMDST_IDLE;
        g_FieldStatePtr->modelCount = g_FieldScripts->numModels;
        g_FieldStatePtr->pcModelId = 0;
        g_FieldStatePtr->characterLock = 0;
        g_FieldStatePtr->suspendWalkAndAnim = 0;
        g_FieldStatePtr->menuDisabled = 0;
        g_FieldStatePtr->reserved = 0;
        g_FieldStatePtr->battlesDisabled = 0;
        g_FieldStatePtr->mapJumpDisabled = 0;
        g_FieldStatePtr->scrloSet = 0;
        FieldInitDefaultValues();
        FieldEventRunInit();
    }
}

void FieldEventUpdate(OT_TYPE* ot) {
    if (g_FieldEventReinit) {
        FieldDebugInitBuffers();
        InitFieldDebugPages();
        g_FieldDebugErrorShown = 0;
        g_DebugCtrlPageOn = 0;
        g_FieldEventReinit = 0;
    }
    if (g_FieldDebugRunMode != DEBUG_RUN_STOP) {
        if (g_FieldDebugRunMode != DEBUG_RUN_STEP || g_DebugStepRequest != 0) {
            FieldEventOpcodeCycle();
        }
    }
    if (g_WindowCount) {
        SystemMenuDrawDialog(g_WindowData, NUM_WINDOWS, ot, g_FieldStatePtr->renderBuffer ^ 1);
    }
}

static void FieldInitDefaultValues(void) {
    s32 i, j;

    for (i = 0; i < LEN(g_FieldMapVars); i++) {
        g_FieldMapVars[i] = 0;
    }
    for (i = 0; i < LEN(g_FieldTempVars); i++) {
        g_FieldTempVars[i] = 0;
    }
    for (i = 0; i < NUM_SCRIPT_PRIORITIES; i++) {
        for (j = 0; j < g_FieldScripts->numEntities; j++) {
            g_SavedFieldScriptPC[j][i] = 0;
            g_FieldScriptSyncState[j][i] = SYNC_NONE;
            g_FieldScriptSyncWaitEntity[j][i] = NO_ENTITY;
            g_FieldWaitCounter[j][i] = 0;
            g_FieldSavedScriptIds[j][i] = 0;
        }
    }
    for (i = 0; i < g_FieldScripts->numEntities; i++) {
        g_FieldScriptPriority[i] = LOWEST_PRIORITY;
        g_EntityToModel[i] = NO_MODEL;
        g_FieldModelAnimId[i] = ANIM_STAND;
        g_FieldModelAnimStatus[i] = ANIMSTATUS_DEFAULT_LOOP;
        g_DebugActorTraced[i] = 0;
    }
    for (i = 0; i < g_FieldScripts->numModels; i++) {
        g_FieldEntityPtr[i].charId = 0;
        g_FieldEntityPtr[i].posX = 0;
        g_FieldEntityPtr[i].posY = 0;
        g_FieldEntityPtr[i].posZ = 0;
        g_FieldEntityPtr[i].posI = 0;
        g_FieldEntityPtr[i].moveEndI = 0;
        g_FieldEntityPtr[i].moveDir = 0;
        g_FieldEntityPtr[i].dir = 0;
        g_FieldEntityPtr[i].activeAnimId = ANIM_STAND;
        g_FieldEntityPtr[i].animSpeed = 1;
        g_FieldEntityPtr[i].moveEndX = 0;
        g_FieldEntityPtr[i].moveEndY = 0;
        g_FieldEntityPtr[i].moveEndZ = 0;
        g_FieldEntityPtr[i].animCurrentFrame = 0;
        g_FieldEntityPtr[i].animLastFrame = 0;
        g_FieldEntityPtr[i].visible = 0;
        g_FieldEntityPtr[i].moveSpeed = 1024;
        g_FieldEntityPtr[i].scriptedMoveMode = SMODE_NONE;
        g_FieldEntityPtr[i].actionArg = 0;
        g_FieldEntityPtr[i].actionState = ACTION_START;
    }
    for (i = 0; i < NUM_BG_GROUPS; i++) {
        g_FieldStatePtr->backgroundGroupStates[i] = 0;
    }
}

static void FieldEventRunInit(void) {
    g_FieldModelCount = 0;
    for (g_CurrentEntity = 0; g_CurrentEntity < g_FieldScripts->numEntities; g_CurrentEntity++) {
        s16 extrasHeaderSize;

        if (g_DebugActorFlags & DEBUG_ANY) {
            FieldDebugStringCopy(g_DebugText, g_FieldDebugActorLabel);
            FieldDebugStringConcat(g_DebugText, GET_ENTITY_NAME(g_CurrentEntity));
            if (g_DebugActorFlags & DEBUG_PAGE) {
                SetStrToDebugRow(DEBUG_PAGE_ACTOR, 0, g_DebugText);
            }
            if (g_DebugActorFlags & DEBUG_WINDOW) {
                DebugPrintToFieldWindow(g_DebugText);
            }
        }

        extrasHeaderSize = g_FieldScripts->numExtras * 4;
        GET_FIELD_SCRIPT_OFFSET(g_FieldScriptPC[g_CurrentEntity], 0,
                                ENTITY_NAME_SIZE * g_FieldScripts->numEntities + ENTITY_SCRIPTS_SIZE * g_CurrentEntity,
                                extrasHeaderSize);

        // Keep executing the init script until we reach 0x00 = RET opcode.
        while ((g_FieldCurrentOpcode = FIELD_SCRIPT_BYTES[g_FieldScriptPC[g_CurrentEntity]]) != 0) {
            g_FieldOpcodes[g_FieldCurrentOpcode]();
        }
        // The main script goes on behind the RET.
        g_FieldScriptPC[g_CurrentEntity]++;
    }
    g_CurrentEntity = 0;
}

// The debug menu runs the scripts step by step and the page shows the current entity.
#define IS_STEPPING(debugFlags)                                                                                        \
    (g_FieldDebugRunMode == DEBUG_RUN_STEP && (debugFlags) & DEBUG_PAGE &&                                             \
     (!(g_DebugActorFlags & DEBUG_TRACED_ONLY) || g_DebugActorTraced[g_CurrentEntity]))

static void FieldEventOpcodeCycle(void) {
    s32 i, j, count;

    // Loop through all entities in field map and execute up to OPCODES_PER_UPDATE
    // opcodes of each entity's active script.
    count = g_FieldScripts->numEntities;
    do {
        if (g_CurrentEntity >= g_FieldScripts->numEntities) {
            g_CurrentEntity = 0;
        }
        if (g_DebugActorFlags & DEBUG_ANY) {
            DebugUpdateActor(DEBUG_PAGE_ACTOR, g_CurrentEntity);
        }
        for (j = OPCODES_PER_UPDATE; j != 0; j--) {
            if (IS_STEPPING(g_DebugLevel)) {
                for (i = 1; i < 9; i++) {
                    SetStrToDebugRow(DEBUG_PAGE_WORD, i, "");
                }
            }
            g_FieldCurrentOpcode = FIELD_SCRIPT_BYTES[g_FieldScriptPC[g_CurrentEntity]];

            // Script can yield early if opcode returns 1.
            if (g_FieldOpcodes[g_FieldCurrentOpcode]()) {
                if (IS_STEPPING(g_DebugLevel)) {
                    g_CurrentEntity++;
                    goto done; // exits both the opcode and entity loops in step mode
                }
                break;
            }
            if (IS_STEPPING(g_DebugLevel)) {
                if (++g_DebugStepCount >= OPCODES_PER_UPDATE) {
                    g_DebugStepCount = 0;
                    g_CurrentEntity++;
                }
                goto done; // leaves both loops in step mode
            }
        }
        g_CurrentEntity++;
        count--;
        if (IS_STEPPING(g_DebugActorFlags)) {
            break;
        }
    } while (count != 0);

done:
    if (g_FieldDebugRunMode == DEBUG_RUN_STEP) {
        g_DebugStepRequest = 0;
    }

    for (count = 0; count < g_FieldScripts->numEntities; count++) {
        if (g_EntityToModel[count] != NO_MODEL &&
            (g_FieldStatePtr->pcModelId != g_EntityToModel[count] || g_FieldStatePtr->characterLock)) {
            switch (g_FieldModelAnimStatus[count]) {
            case ANIMSTATUS_DEFAULT_LOOP:
                if (g_FieldEntityPtr[g_EntityToModel[count]].activeAnimId != g_FieldModelAnimId[count]) {
                    g_FieldEntityPtr[g_EntityToModel[count]].activeAnimId = g_FieldModelAnimId[count];
                    g_FieldEntityPtr[g_EntityToModel[count]].animCurrentFrame = 0;
                } else if (g_FieldEntityPtr[g_EntityToModel[count]].animCurrentFrame >=
                           g_FieldEntityPtr[g_EntityToModel[count]].animLastFrame) {
                    g_FieldEntityPtr[g_EntityToModel[count]].animCurrentFrame = 0;
                }
                break;
            case ANIMSTATUS_DEFAULT_HOLD:
                if (g_FieldEntityPtr[g_EntityToModel[count]].activeAnimId != g_FieldModelAnimId[count]) {
                    g_FieldEntityPtr[g_EntityToModel[count]].activeAnimId = g_FieldModelAnimId[count];
                    g_FieldEntityPtr[g_EntityToModel[count]].animCurrentFrame = 0;
                }
                break;
            case ANIMSTATUS_SCRIPTED_LOOP:
                if (g_FieldEntityPtr[g_EntityToModel[count]].animCurrentFrame >=
                    g_FieldEntityPtr[g_EntityToModel[count]].animLastFrame) {
                    g_FieldEntityPtr[g_EntityToModel[count]].animCurrentFrame = 0;
                }
                break;
            case ANIMSTATUS_PLAY_ONCE_SYNC:
                if (g_FieldEntityPtr[g_EntityToModel[count]].animCurrentFrame >=
                    g_FieldEntityPtr[g_EntityToModel[count]].animLastFrame) {
                    g_FieldModelAnimStatus[count] = ANIMSTATUS_PLAY_ONCE_SYNC_DONE;
                }
                break;
            case ANIMSTATUS_HOLD_FRAME:
                if (g_FieldEntityPtr[g_EntityToModel[count]].animCurrentFrame >= g_FieldModelAnimEndFrame[count]) {
                    g_FieldEntityPtr[g_EntityToModel[count]].animCurrentFrame = g_FieldModelAnimEndFrame[count];
                }
                break;
            case ANIMSTATUS_PLAY_RANGE_SYNC:
                if (g_FieldEntityPtr[g_EntityToModel[count]].animCurrentFrame >= g_FieldModelAnimEndFrame[count] ||
                    g_FieldEntityPtr[g_EntityToModel[count]].animCurrentFrame >=
                        g_FieldEntityPtr[g_EntityToModel[count]].animLastFrame) {
                    g_FieldModelAnimStatus[count] = ANIMSTATUS_PLAY_ONCE_SYNC_DONE;
                }
                break;
            }
        }
    }
}
