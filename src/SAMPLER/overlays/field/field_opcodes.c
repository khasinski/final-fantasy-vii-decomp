//! PSYQ=3.3 CC1=2.6.3 G=8

#include <game.h>
#include <libetc.h>
#include "field/field_private.h"

#define GET_PARAM_U8(offset) (*((u8*)g_FieldScripts + g_FieldScriptPC[g_CurrentEntity] + (offset)))
#define GET_PARAM_S16(value, offset)                                                                                   \
    value = GET_PARAM_U8(offset);                                                                                      \
    value |= (GET_PARAM_U8((offset) + 1) << 8)

#define PC_INC(x) (g_FieldScriptPC[g_CurrentEntity] += (x))
#define PC_DEC(x) (g_FieldScriptPC[g_CurrentEntity] -= (x))

#define GET_PRIORITY(x) (((x) >> 5) & 0x7)
#define GET_SCRIPTID(x) ((x) & 0x1F)

// Frame number past the end of every animation: play it whole.
#define ANIM_FRAME_MAX 254

// clang-format off
typedef enum {
    IF_EQ,
    IF_NOT_EQ,
    IF_GT,
    IF_LT,
    IF_GTE,
    IF_LTE,
    IF_AND,
    IF_XOR,
    IF_OR,
    IF_BIT,
    IF_NOT_BIT
} IfOps;
// clang-format on

// Opcodes that share a function with the ones next to them.
enum {
    OPCODE_REQ = 0x01, // go on at once
    OPCODE_REQSW,      // wait for the script to start
    OPCODE_REQEW,      // wait for the script to end
    OPCODE_KEY = 0x30,
    OPCODE_KEYON,
    OPCODE_KEYOF
};

// Frames that the current script of the current entity still has to wait.
#define WAIT_COUNTER g_FieldWaitCounter[g_CurrentEntity][g_FieldScriptPriority[g_CurrentEntity]]

static s32 SetAndApplyAkao(void);

static const char s_GetDataErr[] = "G data err=";
static const char s_BadEventArg[] = "Bad Event arg!";
static const char s_SetDataErr[] = "S data err=";
static const char s_BadEventCode[] = "Bad Event code!";
static const char s_OperatorErr[] = "ope err=";
static const char s_KeyNow[] = "key now=";
static const char s_KeyCheck[] = "key chk=";
static const char s_ReqewWait[] = "reqew=wait";
static const char s_ReqewEnd[] = "reqew=end";
static const char s_ReqSend[] = "req=send";
static const char s_ReqSkip[] = "req=skip";
static const char s_ReqwBusy[] = "reqw=busy";
static const char s_AnimStatus[] = "anm status=";

char g_FieldDebugActorLabel[8] = "Actor:";
char g_FieldDebugWordLabel[8] = "Word:";

void DebugUpdateActor(s16 pageId, s16 entityId) {
    if (pageId == DEBUG_PAGE_ACTOR) {
        if (!(g_DebugActorFlags & DEBUG_TRACED_ONLY) || g_DebugActorTraced[entityId]) {
            g_DebugLastActor = entityId;
            if (g_DebugActorTraced[entityId]) {
                FieldDebugPageSetColor(DEBUG_PAGE_ACTOR, 63, 3, 63);
            } else {
                FieldDebugPageSetColor(DEBUG_PAGE_ACTOR, 63, 63, 63);
            }
            FieldDebugStringCopy(g_DebugText, g_FieldDebugActorLabel);
        } else {
            return;
        }
    } else {
        FieldDebugStringCopy(g_DebugText, "ctrl:");
    }

    FieldDebugStringConcat(g_DebugText, GET_ENTITY_NAME(entityId));
    if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
        SetStrToDebugRow(pageId, 0, g_DebugText);
    }
    if (g_DebugActorFlags & DEBUG_WINDOW) {
        DebugPrintToFieldWindow(g_DebugText);
    }
    FieldDebugStringCopy(g_DebugText, "RqLv=");
    FieldDebugStringU8hex(g_FieldScriptPriority[entityId], g_DebugMessageBuffer);
    FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
    FieldDebugStringConcat(g_DebugText, " Tg=");

    switch (g_FieldSavedScriptIds[entityId][g_FieldScriptPriority[entityId]]) {
    case 0:
        FieldDebugStringConcat(g_DebugText, "dft");
        break;
    case 1:
        FieldDebugStringConcat(g_DebugText, "tlk");
        break;
    case 2:
        FieldDebugStringConcat(g_DebugText, "psh");
        break;
    default:
        FieldDebugStringU16hex(g_FieldSavedScriptIds[entityId][g_FieldScriptPriority[entityId]], g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        break;
    }

    if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
        SetStrToDebugRow(pageId, 1, g_DebugText);
    }
    if (g_DebugActorFlags & DEBUG_WINDOW) {
        DebugPrintToFieldWindow(g_DebugText);
    }

    if (g_EntityToModel[entityId] == NO_MODEL) {
        FieldDebugStringCopy(g_DebugText, "Abst");
    } else {
        FieldDebugStringCopy(g_DebugText, "man=");
        FieldDebugStringU16hex(g_EntityToModel[entityId], g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " dir=");
        FieldDebugStringU16hex(g_FieldModels[g_EntityToModel[entityId]].Dir, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
    }
    if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
        SetStrToDebugRow(pageId, 2, g_DebugText);
    }
    if (g_DebugActorFlags & DEBUG_WINDOW) {
        DebugPrintToFieldWindow(g_DebugText);
    }

    if (g_EntityToModel[entityId] != NO_MODEL) {
        FieldDebugStringCopy(g_DebugText, "X=");
        FieldDebugStringU32hex(g_FieldModels[g_EntityToModel[entityId]].PosX >> 12, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " Y=");
        FieldDebugStringU32hex(g_FieldModels[g_EntityToModel[entityId]].PosY >> 12, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 3, g_DebugText);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "Z=");
        FieldDebugStringU32hex(g_FieldModels[g_EntityToModel[entityId]].PosZ >> 12, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " I=");
        FieldDebugStringU32hex(g_FieldModels[g_EntityToModel[entityId]].PosI, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 4, g_DebugText);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "anm=");
        FieldDebugStringU16hex(g_FieldModels[g_EntityToModel[entityId]].activeAnimId, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, ".");
        FieldDebugStringU16hex(g_FieldModels[g_EntityToModel[entityId]].animCurrentFrame, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, ".");
        FieldDebugStringU16hex(g_FieldModels[g_EntityToModel[entityId]].animLastFrame, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 5, g_DebugText);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
    } else if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
        SetStrToDebugRow(pageId, 3, "");
        SetStrToDebugRow(pageId, 4, "");
        SetStrToDebugRow(pageId, 5, "");
    }
}

// Shows the name of the opcode and its first numParams bytes.
static void DebugPrintOpcode(const char* name, s32 numParams) {
    s32 param;
    s32 end;
    s32 left;

    left = numParams;
    if (!(g_DebugActorFlags & DEBUG_TRACED_ONLY) || g_DebugActorTraced[g_CurrentEntity] != 0) {
        FieldDebugStringCopy(g_DebugText, g_FieldDebugWordLabel);
        FieldDebugStringConcat(g_DebugText, name);
        if (g_DebugLevel & DEBUG_PAGE) {
            SetStrToDebugRow(DEBUG_PAGE_WORD, 0, g_DebugText);
        }
        if (g_DebugLevel & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        for (end = left + 1; left != 0; left--) {
            FieldDebugStringCopy(g_DebugText, "arg");
            param = end - left;
            FieldDebugStringU8hex(param, g_DebugMessageBuffer);
            FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
            FieldDebugStringConcat(g_DebugText, "=");
            FieldDebugStringU16hex(GET_PARAM_U8(param), g_DebugMessageBuffer);
            FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
            if (g_DebugLevel & DEBUG_PAGE) {
                SetStrToDebugRow(DEBUG_PAGE_WORD, (s16)param, g_DebugText);
            }
            if (g_DebugLevel & DEBUG_WINDOW) {
                DebugPrintToFieldWindow(g_DebugText);
            }
        }
    }
}

inline void FieldDebugAddParseValueToPage2(const char* str, s32 val, s32 digits) {
    if (!(g_DebugActorFlags & DEBUG_TRACED_ONLY) || g_DebugActorTraced[g_CurrentEntity]) {
        FieldDebugStringCopy(g_DebugText, str);
        switch (digits) {
        case 1:
            FieldDebugStringU8hex(val, g_DebugMessageBuffer);
            break;
        case 2:
            FieldDebugStringU16hex(val, g_DebugMessageBuffer);
            break;
        case 4:
            FieldDebugStringU32hex(val, g_DebugMessageBuffer);
            break;
        default:
            FieldDebugStringCopy(g_DebugMessageBuffer, "");
            break;
        }
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_FieldDebugValueFlags & DEBUG_PAGE) {
            AddStrNextDebugRow(DEBUG_PAGE_VALUES, g_DebugText);
        }
        if (g_FieldDebugValueFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
    }
}

static u8 FieldEventReadMemoryU8(s16 bank, s16 offset) {
    s32 indx;
    u8 value;
    u8 bankId;

    switch (bank) {
    case 1:
        bankId = GET_PARAM_U8(1) >> 4;
        break;
    case 2:
        bankId = GET_PARAM_U8(1) & 0xF;
        break;
    case 3:
        bankId = GET_PARAM_U8(2) >> 4;
        break;
    case 4:
        bankId = GET_PARAM_U8(2) & 0xF;
        break;
    case 5:
        bankId = GET_PARAM_U8(3) >> 4;
        break;
    case 6:
        bankId = GET_PARAM_U8(3) & 0xF;
        break;
    }

    switch (bankId) {
    case 0:
        value = GET_PARAM_U8(offset);
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("G cons=", value, 2);
        }
        return value;
    case 1:
    case 2:
        indx = GET_PARAM_U8(offset);
        value = g_FieldMemoryBank1[indx];
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("G indx=", indx, 4);
            FieldDebugAddParseValueToPage2("G glov=", value, 2);
        }
        return value;
    case 3:
    case 4:
        indx = GET_PARAM_U8(offset) | 0x100;
        value = g_FieldMemoryBank1[indx];
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("G indx=", indx, 4);
            FieldDebugAddParseValueToPage2("G glov=", value, 2);
        }
        return value;
    case 5:
    case 6:
        indx = GET_PARAM_U8(offset);
        value = g_FieldMapVars[indx];
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("G indx=", indx, 4);
            FieldDebugAddParseValueToPage2("G mapv=", value, 2);
        }
        return value;
    }
    if (g_FieldDebugValueFlags & DEBUG_ANY) {
        FieldDebugAddParseValueToPage2(s_GetDataErr, bankId, 2);
    }
    FieldEventDebugError(s_BadEventArg);
    return 0;
}

static void FieldEventWriteMemoryU8(s16 bank, s16 offset, u8 value) {
    u8 bankId;
    s32 indx;

    switch (bank) {
    case 1:
        bankId = GET_PARAM_U8(1) >> 4;
        break;
    case 2:
        bankId = GET_PARAM_U8(1) & 0xF;
        break;
    case 3:
        bankId = GET_PARAM_U8(2) >> 4;
        break;
    case 4:
        bankId = GET_PARAM_U8(2) & 0xF;
        break;
    case 5:
        bankId = GET_PARAM_U8(3) >> 4;
        break;
    case 6:
        bankId = GET_PARAM_U8(3) & 0xF;
        break;
    }

    switch (bankId) {
    case 1:
    case 2:
        indx = GET_PARAM_U8(offset);
        g_FieldMemoryBank1[indx] = value;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("S indx=", indx, 4);
            FieldDebugAddParseValueToPage2("S glov=", value, 2);
        }
        return;
    case 3:
    case 4:
        indx = GET_PARAM_U8(offset) | 0x100;
        g_FieldMemoryBank1[indx] = value;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("S indx=", indx, 4);
            FieldDebugAddParseValueToPage2("S glov=", value, 2);
        }
        return;
    case 5:
    case 6:
        indx = GET_PARAM_U8(offset);
        g_FieldMapVars[indx] = value;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("S indx=", indx, 4);
            FieldDebugAddParseValueToPage2("S mapv=", value, 2);
        }
        return;
    }
    if (g_FieldDebugValueFlags & DEBUG_ANY) {
        FieldDebugAddParseValueToPage2(s_SetDataErr, bankId, 2);
    }
    FieldEventDebugError(s_BadEventArg);
}

static s16 FieldEventReadMemoryS16(s16 bank, s16 offset) {
    u8 bankId;
    s32 indx;
    s16 value;

    switch (bank) {
    case 1:
        bankId = GET_PARAM_U8(1) >> 4;
        break;
    case 2:
        bankId = GET_PARAM_U8(1) & 0xF;
        break;
    case 3:
        bankId = GET_PARAM_U8(2) >> 4;
        break;
    case 4:
        bankId = GET_PARAM_U8(2) & 0xF;
        break;
    case 5:
        bankId = GET_PARAM_U8(3) >> 4;
        break;
    case 6:
        bankId = GET_PARAM_U8(3) & 0xF;
        break;
    }

    switch (bankId) {
    case 0:
        GET_PARAM_S16(value, offset);
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("G cons=", value, 4);
        }
        return value;
    case 2:
        indx = GET_PARAM_U8(offset);
        value = g_FieldMemoryBank1[indx];
        value |= g_FieldMemoryBank1[indx + 1] << 8;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("G indx=", indx, 4);
            FieldDebugAddParseValueToPage2("G glov=", value, 4);
        }
        return value;
    case 4:
        indx = GET_PARAM_U8(offset) | 0x100;
        value = g_FieldMemoryBank1[indx];
        value = g_FieldMemoryBank1[indx + 1] << 8; //! @bug drops the low byte
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("G indx=", indx, 4);
            FieldDebugAddParseValueToPage2("G glov=", value, 4);
        }
        return value;
    case 6:
        indx = GET_PARAM_U8(offset);
        value = g_FieldMapVars[indx];
        value |= g_FieldMapVars[indx + 1] << 8;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("G indx=", indx, 4);
            FieldDebugAddParseValueToPage2("G mapv=", value, 4);
        }
        return value;
    }
    if (g_FieldDebugValueFlags & DEBUG_ANY) {
        FieldDebugAddParseValueToPage2(s_GetDataErr, bankId, 2);
    }
    FieldEventDebugError(s_BadEventArg);
    return 0;
}

static void FieldEventWriteMemoryS16(s16 bank, s16 offset, s16 value) {
    u8 bankId;
    s32 indx;

    switch (bank) {
    case 1:
        bankId = GET_PARAM_U8(1) >> 4;
        break;
    case 2:
        bankId = GET_PARAM_U8(1) & 0xF;
        break;
    case 3:
        bankId = GET_PARAM_U8(2) >> 4;
        break;
    case 4:
        bankId = GET_PARAM_U8(2) & 0xF;
        break;
    case 5:
        bankId = GET_PARAM_U8(3) >> 4;
        break;
    case 6:
        bankId = GET_PARAM_U8(3) & 0xF;
        break;
    }

    switch (bankId) {
    case 2:
        indx = GET_PARAM_U8(offset);
        g_FieldMemoryBank1[indx] = (u8)value;
        g_FieldMemoryBank1[indx + 1] = value >> 8;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("S indx=", indx, 4);
            FieldDebugAddParseValueToPage2("S glov=", value, 4);
        }
        return;
    case 4:
        indx = GET_PARAM_U8(offset) | 0x100;
        g_FieldMemoryBank1[indx] = (u8)value;
        g_FieldMemoryBank1[indx + 1] = value >> 8;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("S indx=", indx, 4);
            FieldDebugAddParseValueToPage2("S glov=", value, 4);
        }
        return;
    case 6:
        indx = GET_PARAM_U8(offset);
        g_FieldMapVars[indx] = (u8)value;
        g_FieldMapVars[indx + 1] = value >> 8;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("S indx=", indx, 4);
            FieldDebugAddParseValueToPage2("S mapv=", value, 4);
        }
        return;
    }
    if (g_FieldDebugValueFlags & DEBUG_ANY) {
        FieldDebugAddParseValueToPage2(s_SetDataErr, bankId, 2);
    }
    FieldEventDebugError(s_BadEventArg);
}

// This is called when the script tries to execute an invalid opcode
s32 OpcodeFuncBad(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugStringU16hex(g_FieldCurrentOpcode, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugMessageBuffer, "???");
        DebugPrintOpcode(g_DebugMessageBuffer, 8);
        FieldDebugPageSetColor(DEBUG_PAGE_WORD, 0x7F, 0, 0);
    } else {
        FieldEventDebugError(s_BadEventCode);
    }
    return 0;
}

/**
 * @brief Opcode 0x24 - **WAIT** - Wait
 *
 * Memory layout:
 *
 * | 0x24 | A |
 *
 * - const UShort A: Amount (number of frames) to wait.
 * @details
 * The counter of the current entity and priority is 0 by default. The opcode
 * then sets it to how many frames to wait before returning 1, which halts
 * execution of the script until next frame.
 *
 * If parameter == 0, the opcode behaves the same way as NOP.
 *
 * The opcode is then called once per frame, decrementing the counter until it
 * reaches 1, at which point it's set to 0 and 0 is returned, which
 * tells the script parser to continue executing next opcode.
 */
s32 OpcodeFuncWait(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wait", 2);
    }

    if (WAIT_COUNTER == 0) {
        GET_PARAM_S16(WAIT_COUNTER, 1);
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("wait=", WAIT_COUNTER, 4);
        }
        if (WAIT_COUNTER == 0) {
            PC_INC(3);
            return 1;
        }
        return 1;
    }

    if (WAIT_COUNTER == 1) {
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("wait=", 1, 4);
        }
        WAIT_COUNTER = 0;
        PC_INC(3);
        return 0;
    }

    if (g_FieldDebugValueFlags & DEBUG_ANY) {
        FieldDebugAddParseValueToPage2("wait=", WAIT_COUNTER, 4);
    }

    WAIT_COUNTER--;
    return 1;
}

s32 OpcodeFuncSet(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("set", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncSet2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("set2", 4);
    }
    FieldEventWriteMemoryS16(1, 2, FieldEventReadMemoryS16(2, 3));
    PC_INC(5);
    return 0;
}

s32 OpcodeFuncBiton(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("biton", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) | (1 << FieldEventReadMemoryU8(2, 3)));
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncBitof(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("bitof", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) & ~(1 << FieldEventReadMemoryU8(2, 3)));
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncBitxr(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("bitxr", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) ^ (1 << FieldEventReadMemoryU8(2, 3)));
    PC_INC(4);
    return 0;
}

static inline u32 IfCheck(void) {
    u8 ope;
    u8 result;

    ope = GET_PARAM_U8(4);
    switch (ope) {
    case IF_EQ:
        result = FieldEventReadMemoryU8(1, 2) == FieldEventReadMemoryU8(2, 3);
        break;
    case IF_NOT_EQ:
        result = FieldEventReadMemoryU8(1, 2) != FieldEventReadMemoryU8(2, 3);
        break;
    case IF_GT:
        result = FieldEventReadMemoryU8(1, 2) > FieldEventReadMemoryU8(2, 3);
        break;
    case IF_LT:
        result = FieldEventReadMemoryU8(1, 2) < FieldEventReadMemoryU8(2, 3);
        break;
    case IF_GTE:
        result = FieldEventReadMemoryU8(1, 2) >= FieldEventReadMemoryU8(2, 3);
        break;
    case IF_LTE:
        result = FieldEventReadMemoryU8(1, 2) <= FieldEventReadMemoryU8(2, 3);
        break;
    case IF_AND:
        result = FieldEventReadMemoryU8(1, 2) & FieldEventReadMemoryU8(2, 3);
        break;
    case IF_XOR:
        result = FieldEventReadMemoryU8(1, 2) ^ FieldEventReadMemoryU8(2, 3);
        break;
    case IF_OR:
        result = FieldEventReadMemoryU8(1, 2) | FieldEventReadMemoryU8(2, 3);
        break;
    case IF_BIT:
        result = FieldEventReadMemoryU8(1, 2) & (1 << FieldEventReadMemoryU8(2, 3));
        break;
    case IF_NOT_BIT:
        result = FieldEventReadMemoryU8(1, 2) & (1 << FieldEventReadMemoryU8(2, 3));
        result = result < 1;
        break;
    default:
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2(s_OperatorErr, ope, 2);
        }
        break;
    }
    return result;
}

s32 OpcodeFuncIf(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("if", 5);
    }
    if (IfCheck()) {
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("if=O", 0, 0);
        }
        // If comparison is true, continue executing next opcode.
        PC_INC(6);
    } else {
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("if=X", 0, 0);
        }
        // If comparison is false, jump number of bytes give in last parameter
        // from last parameter.
        PC_INC(GET_PARAM_U8(5) + 5);
    }
    return 0;
}

static inline u32 If2CheckSigned(void) {
    u8 ope;
    u8 result;

    ope = GET_PARAM_U8(6);
    switch (ope) {
    case IF_EQ:
        result = FieldEventReadMemoryS16(1, 2) == FieldEventReadMemoryS16(2, 4);
        break;
    case IF_NOT_EQ:
        result = FieldEventReadMemoryS16(1, 2) != FieldEventReadMemoryS16(2, 4);
        break;
    case IF_GT:
        result = FieldEventReadMemoryS16(1, 2) > FieldEventReadMemoryS16(2, 4);
        break;
    case IF_LT:
        result = FieldEventReadMemoryS16(1, 2) < FieldEventReadMemoryS16(2, 4);
        break;
    case IF_GTE:
        result = FieldEventReadMemoryS16(1, 2) >= FieldEventReadMemoryS16(2, 4);
        break;
    case IF_LTE:
        result = FieldEventReadMemoryS16(1, 2) <= FieldEventReadMemoryS16(2, 4);
        break;
    case IF_AND:
        result = FieldEventReadMemoryS16(1, 2) & FieldEventReadMemoryS16(2, 4);
        break;
    case IF_XOR:
        result = FieldEventReadMemoryS16(1, 2) ^ FieldEventReadMemoryS16(2, 4);
        break;
    case IF_OR:
        result = FieldEventReadMemoryS16(1, 2) | FieldEventReadMemoryS16(2, 4);
        break;
    case IF_BIT:
        result = FieldEventReadMemoryS16(1, 2) & (1 << FieldEventReadMemoryS16(2, 4));
        break;
    case IF_NOT_BIT:
        result = FieldEventReadMemoryS16(1, 2) & (1 << FieldEventReadMemoryS16(2, 4));
        result = result < 1;
        break;
    default:
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2(s_OperatorErr, ope, 2);
        }
        break;
    }
    return result;
}

/*
 * Field-script opcode IF2: If, 2 bytes, signed
 *
 * Compares two s16 using a given logical operator.
 */
s32 OpcodeFuncIf2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("if2", 7);
    }
    if (If2CheckSigned() != 0) {
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("if=O", 0, 0);
        }
        PC_INC(8);
    } else {
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("if=X", 0, 0);
        }
        PC_INC(GET_PARAM_U8(7) + 7);
    }
    return 0;
}

/*
 * Field-script opcodes KEY!, KEYON and KEYOF: Key check
 *
 * Jumps ahead given number of bytes if given key(s) are not held, were not
 * pressed or were not released this frame.
 * All key opcodes only check the lower half word which contains the keys
 * for controller 1.
 */
s32 OpcodeFuncKey(void) {
    u16 keys;
    u16 param;

    switch (g_FieldCurrentOpcode) {
    case OPCODE_KEY:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("key!", 3);
        }
        keys = g_pFieldState->activeKeys;
        break;
    case OPCODE_KEYON:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("key+", 3);
        }
        keys = g_pFieldState->pressedKeys;
        break;
    case OPCODE_KEYOF:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("key-", 3);
        }
        keys = g_pFieldState->releasedKeys;
        break;
    }

    GET_PARAM_S16(param, 1);
    if (g_FieldDebugValueFlags & DEBUG_ANY) {
        FieldDebugAddParseValueToPage2(s_KeyNow, keys, 4);
        FieldDebugAddParseValueToPage2(s_KeyCheck, param, 4);
    }
    if (keys & param) {
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("key=O", 0, 0);
        }
        PC_INC(4);
    } else {
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2("key=X", 0, 0);
        }
        PC_INC(GET_PARAM_U8(3) + 3);
    }
    return 0;
}

/*
 * Field-script opcodes REQ, REQSW and REQEW: run a script of another entity.
 */
s32 OpcodeFuncReq(void) {
    s32 scriptOffset;
    s32 entityDataSize;
    s32 extrasHeaderSize;
    u8 target;
    u8 priority;
    u8 scriptId;

    target = GET_PARAM_U8(1);
    priority = GET_PRIORITY(GET_PARAM_U8(2));
    scriptId = GET_SCRIPTID(GET_PARAM_U8(2));

    if (g_FieldDebugValueFlags & DEBUG_ANY) {
        FieldDebugStringCopy(g_DebugMessageBuffer, "req=");
        FieldDebugStringConcat(g_DebugMessageBuffer, GET_ENTITY_NAME(target));
        FieldDebugStringConcat(g_DebugMessageBuffer, "/");
        FieldDebugAddParseValueToPage2(g_DebugMessageBuffer, scriptId, 2);
    }

    switch (g_FieldCurrentOpcode) {
    case OPCODE_REQ:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("req", 2);
        }
        break;
    case OPCODE_REQSW:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("reqsw", 2);
        }
        break;
    case OPCODE_REQEW:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("reqew", 2);
        }
        if (g_FieldScriptSyncWaitEntity[target][priority] == g_CurrentEntity) {
            switch (g_FieldScriptSyncState[target][priority]) {
            case SYNC_WAITING:
                if (g_FieldDebugValueFlags & DEBUG_ANY) {
                    FieldDebugAddParseValueToPage2(s_ReqewWait, 0, 0);
                }
                return 1;
            case SYNC_DONE:
                if (g_FieldDebugValueFlags & DEBUG_ANY) {
                    FieldDebugAddParseValueToPage2(s_ReqewEnd, 0, 0);
                }
                g_FieldScriptSyncState[target][priority] = SYNC_NONE;
                g_FieldScriptSyncWaitEntity[target][priority] = NO_ENTITY;
                PC_INC(3);
                return 0;
            }
        }
        break;
    }

    if (g_FieldScriptPriority[target] < priority) {
        g_FieldSavedScriptIds[target][priority] = scriptId;
        g_SavedFieldScriptPC[target][g_FieldScriptPriority[target]] = g_FieldScriptPC[target];

        extrasHeaderSize = (s16)(g_FieldScripts->numExtras * 4);
        scriptOffset = scriptId * 2;
        entityDataSize = target * 32;

        GET_FIELD_SCRIPT_OFFSET(g_FieldScriptPC[target], scriptOffset,
                                entityDataSize + (g_FieldScripts->numEntities << 3), extrasHeaderSize);

        g_FieldScriptPriority[target] = priority;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2(s_ReqSend, 0, 0);
        }

        switch (g_FieldCurrentOpcode) {
        case OPCODE_REQ:
        case OPCODE_REQSW:
            PC_INC(3);
            return 0;
        case OPCODE_REQEW:
            g_FieldScriptSyncWaitEntity[target][priority] = g_CurrentEntity;
            g_FieldScriptSyncState[target][priority] = SYNC_WAITING;
            return 1;
        }
    } else if (g_FieldScriptPriority[target] == priority || g_SavedFieldScriptPC[target][priority] != 0) {
        switch (g_FieldCurrentOpcode) {
        case OPCODE_REQ:
            PC_INC(3);
            if (g_FieldDebugValueFlags & DEBUG_ANY) {
                FieldDebugAddParseValueToPage2(s_ReqSkip, 0, 0);
            }
            return 0;
        case OPCODE_REQSW:
        case OPCODE_REQEW:
            if (g_FieldDebugValueFlags & DEBUG_ANY) {
                FieldDebugAddParseValueToPage2(s_ReqwBusy, 0, 0);
            }
        }
        return 1;
    } else {
        s32 scriptOffset;
        s32 entityDataSize;
        s32 extrasHeaderSize;

        g_FieldSavedScriptIds[target][priority] = scriptId;
        g_SavedFieldScriptPC[target][g_FieldScriptPriority[target]] = g_FieldScriptPC[target];

        extrasHeaderSize = (s16)(g_FieldScripts->numExtras * 4);
        scriptOffset = scriptId * 2;
        entityDataSize = target * 32;

        GET_FIELD_SCRIPT_OFFSET(g_FieldScriptPC[target], scriptOffset,
                                entityDataSize + (g_FieldScripts->numEntities << 3), extrasHeaderSize);

        g_FieldScriptPriority[target] = priority;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2(s_ReqSend, 0, 0);
        }

        switch (g_FieldCurrentOpcode) {
        case OPCODE_REQ:
        case OPCODE_REQSW:
            PC_INC(3);
            return 0;
        case OPCODE_REQEW:
            g_FieldScriptSyncWaitEntity[target][priority] = g_CurrentEntity;
            g_FieldScriptSyncState[target][priority] = SYNC_WAITING;
            return 1;
        }
    }
    return 1;
}

s32 OpcodeFuncRet(void) {
    u16* fieldScriptPC;
    u16 (*savedPC)[8];
    u16* savedRow;
    u16 scriptPc;
    u32 entity;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("ret", 0);
    }
    if (g_FieldScriptPriority[g_CurrentEntity] >= LOWEST_PRIORITY) {
        return 1;
    }

    if (g_FieldScriptSyncState[g_CurrentEntity][g_FieldScriptPriority[g_CurrentEntity]] == SYNC_WAITING) {
        g_FieldScriptSyncState[g_CurrentEntity][g_FieldScriptPriority[g_CurrentEntity]] = SYNC_DONE;
    }

    g_FieldScriptPriority[g_CurrentEntity]++;

    entity = g_CurrentEntity;
    savedPC = g_SavedFieldScriptPC;
    fieldScriptPC = g_FieldScriptPC;

    savedRow = savedPC[entity];
    scriptPc = savedRow[g_FieldScriptPriority[entity]];
    fieldScriptPC[entity] = scriptPc;

    while (scriptPc == 0 && g_FieldScriptPriority[entity] < LOWEST_PRIORITY) {
        u16* activePcSlot;
        u16* loopSavedRow;
        u16 nextPc;

        g_FieldScriptPriority[g_CurrentEntity]++;
        entity = g_CurrentEntity;

        activePcSlot = (u16*)((entity * sizeof(*fieldScriptPC)) + (u_long)fieldScriptPC);
        loopSavedRow = (u16*)((entity * sizeof(*savedPC)) + (u_long)savedPC);
        nextPc = loopSavedRow[g_FieldScriptPriority[entity]];

        *activePcSlot = nextPc;
        scriptPc = nextPc;
    }

    g_SavedFieldScriptPC[g_CurrentEntity][g_FieldScriptPriority[g_CurrentEntity]] = 0;
    if (g_FieldDebugValueFlags & DEBUG_ANY) {
        FieldDebugAddParseValueToPage2("ret=", g_FieldScriptPriority[g_CurrentEntity], 2);
    }
    return 0;
}

s32 OpcodeFuncBack(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("back", 1);
    }
    PC_DEC(GET_PARAM_U8(1));
    return 1;
}

s32 OpcodeFuncLback(void) {
    u16 param;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("lback", 2);
    }
    GET_PARAM_S16(param, 1);
    PC_DEC(param);
    return 1;
}

s32 OpcodeFuncSkip(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("skip", 1);
    }
    PC_INC(GET_PARAM_U8(1) + 1);
    return 0;
}

s32 OpcodeFuncLskip(void) {
    u16 param;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("lskip", 2);
    }
    GET_PARAM_S16(param, 1);
    PC_INC(param + 1);
    return 0;
}

s32 OpcodeFuncMjump(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mjump", 8);
    }

    switch (g_pFieldState->eventCmd) {
    case EVTCMD_NONE:
        g_pFieldState->eventCmd = EVTCMD_FIELD_MAP_CHANGE;
        g_pFieldState->movieCommandState = MOVCMD_IDLE;
        GET_PARAM_S16(g_pFieldState->eventCmdParam, 1);
        GET_PARAM_S16(g_pFieldState->pcPosX, 3);
        GET_PARAM_S16(g_pFieldState->pcPosY, 5);
        GET_PARAM_S16(g_pFieldState->pcPosI, 7);
        g_pFieldState->pcDirection = GET_PARAM_U8(9);
        return 1;
    case EVTCMD_FIELD_MAP_CHANGE:
        if (g_pFieldState->movieCommandState == MOVCMD_DONE) {
            PC_INC(10);
            g_pFieldState->eventCmd = EVTCMD_NONE;
            return 0;
        }
    }
    return 1;
}

s32 OpcodeFuncBatle(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("batle", 3);
    }

    if (g_pFieldState->eventCmd != EVTCMD_NONE && g_pFieldState->eventCmd != EVTCMD_ENTERING_BATTLE) {
        return 1;
    }
    if (g_pFieldState->eventCmd == EVTCMD_NONE) {
        g_pFieldState->eventCmd = EVTCMD_ENTERING_BATTLE;
        g_pFieldState->eventCmdParam = FieldEventReadMemoryS16(2, 2);
        g_pFieldState->movieCommandState = MOVCMD_IDLE;
        g_FieldEventReinit = 1;
        return 1;
    }
    if (g_pFieldState->eventCmd == EVTCMD_ENTERING_BATTLE && g_pFieldState->movieCommandState == MOVCMD_DONE) {
        PC_INC(4);
        g_pFieldState->eventCmd = EVTCMD_NONE;
        g_pFieldState->movieCommandState = MOVCMD_IDLE;
        return 0;
    }
    return 1;
}

inline void FieldEventClearAkaoStruct(void) {
    s32 i;
    AkaoCmd* cmd;

    cmd = &g_AkaoCmd;
    cmd->opcode = 0;
    for (i = 0; i < 6; i++) {
        cmd->params[i] = 0;
    }
}

s32 OpcodeFuncAkao(void) {
    s32 opcode;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("akao", 3);
    }
    FieldEventClearAkaoStruct();
    opcode = GET_PARAM_U8(4);
    g_AkaoCmd.opcode = opcode;
    g_AkaoCmd.params[0] = FieldEventReadMemoryU8(1, 5);
    g_AkaoCmd.params[1] = FieldEventReadMemoryS16(2, 6);
    g_AkaoCmd.params[2] = FieldEventReadMemoryS16(3, 8);
    g_AkaoCmd.params[3] = FieldEventReadMemoryS16(4, 10);
    g_AkaoCmd.params[4] = FieldEventReadMemoryS16(6, 12);
    AkaoExec();
    PC_INC(14);
    return 0;
}

s32 OpcodeFuncSe(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("se", 3);
    }
    FieldEventClearAkaoStruct();
    g_AkaoCmd.opcode = AKAO_PLAY_SOUND;
    g_AkaoCmd.params[0] = FieldEventReadMemoryU8(2, 4);
    g_AkaoCmd.params[1] = FieldEventReadMemoryS16(1, 2);
    AkaoExec();
    PC_INC(5);
    return 0;
}

s32 OpcodeFuncMusic(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("music", 1);
    }
    FieldEventClearAkaoStruct();
    g_AkaoCmd.opcode = AKAO_PLAY_MUSIC;
    return SetAndApplyAkao();
}

s32 OpcodeFuncMusvt(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("musvt", 1);
    }
    FieldEventClearAkaoStruct();
    g_AkaoCmd.opcode = AKAO_PLAY_MUSIC_SAVE_CURR;
    return SetAndApplyAkao();
}

s32 OpcodeFuncMusvm(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("musvm", 1);
    }
    FieldEventClearAkaoStruct();
    g_AkaoCmd.opcode = AKAO_PLAY_MUSIC_SWAP_SAVED;
    return SetAndApplyAkao();
}

static inline u32 GetAkaoBlockOffset(s16 akaoId) {
    u_long akaoData;
    u32 akaoOffset;

    akaoData = akaoId * 4 + g_FieldScripts->numEntities * 8 + (u_long)g_FieldScripts;
    akaoOffset = ((u8*)akaoData)[sizeof(FieldScriptHeader)];
    akaoOffset |= ((u8*)akaoData)[sizeof(FieldScriptHeader) + 1] << 8;
    akaoOffset |= ((u8*)akaoData)[sizeof(FieldScriptHeader) + 2] << 16;
    akaoOffset |= ((u8*)akaoData)[sizeof(FieldScriptHeader) + 3] << 24;
    return akaoOffset;
}

// The parameter is an index into the AKAO block of the field file, which contains
// the list of music tracks available for current field.
static s32 SetAndApplyAkao(void) {
    g_AkaoCmd.params[0] = (u_long)((u8*)g_FieldScripts + GetAkaoBlockOffset(GET_PARAM_U8(1)));
    AkaoExec();
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncScrlo(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("scrlo", 1);
    }
    g_pFieldState->scrloSet = GET_PARAM_U8(1);
    PC_INC(2);
    return 0;
}

/*
 * Field-script opcode UC: lock or unlock player control.
 *
 * A nonzero operand freezes the player character.
 */
s32 OpcodeFuncUc(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("uc", 1);
    }
    g_pFieldState->characterLock = GET_PARAM_U8(1);
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncMpdsp(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mpdsp", 1);
    }
    g_pFieldState->mpdspSet = GET_PARAM_U8(1);
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncMvcam(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mvcam", 1);
    }
    g_pFieldState->movieCamDisabled = GET_PARAM_U8(1);
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncGmovr(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("gmovr", 0);
    }
    g_pFieldState->eventCmd = EVTCMD_GAME_OVER;
    g_pFieldState->movieCommandState = MOVCMD_IDLE;
    return 1;
}

/*
 * Field-script opcode CC: hand player control to another entity.
 *
 * The operand is a script entity id; if that entity has a field model
 * assigned (g_EntityToModel entry != NO_MODEL) it becomes the new player model.
 */
s32 OpcodeFuncCc(void) {
    u8 charId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("cc", 1);
    }
    charId = GET_PARAM_U8(1);
    if (g_EntityToModel[charId] != NO_MODEL) {
        g_pFieldState->pcModelId = g_EntityToModel[charId];
    }
    PC_INC(2);
    return 0;
}

/*
 * Field-script opcode CHAR: attach a field model to the current entity.
 *
 * Allocates the next model slot (g_FieldModelCount) for the executing entity,
 * records the mapping in g_EntityToModel and initializes the model with the
 * model id from the opcode operand and the owning entity id.
 */
s32 OpcodeFuncChar(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("char", 1);
    }
    g_EntityToModel[g_CurrentEntity] = g_FieldModelCount++;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].charId = GET_PARAM_U8(1);
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].visible = 1;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].activeAnimId = 0;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].entityId = g_CurrentEntity;
    PC_INC(2);
    return 0;
}

/*
 * Field-script opcode DFANM: set the default (looping) animation of the
 * entity's model.
 *
 * A model holding the last frame of a script animation is
 * released so the new default animation starts playing.
 */
s32 OpcodeFuncDfanm(void) {
    u8 animStatus;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("dfanm", 1);
    }
    g_FieldModelAnimId[g_CurrentEntity] = GET_PARAM_U8(1);
    animStatus = g_FieldModelAnimStatus[g_CurrentEntity];
    if (animStatus == ANIMSTATUS_DEFAULT_HOLD || animStatus == ANIMSTATUS_HOLD_FRAME) {
        g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_DEFAULT_LOOP;
    }
    PC_INC(2);
    return 1;
}

/*
 * Field-script opcode ANIME: play an animation on the entity's model and
 * wait for its end. Then the model returns to its default animation.
 */
s32 OpcodeFuncAnime(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("anime", 1);
    }
    if (g_FieldDebugValueFlags & DEBUG_ANY) {
        FieldDebugAddParseValueToPage2(s_AnimStatus, g_FieldModelAnimStatus[g_CurrentEntity], 2);
    }

    switch (g_FieldModelAnimStatus[g_CurrentEntity]) {
    case ANIMSTATUS_DEFAULT_LOOP:
    case ANIMSTATUS_DEFAULT_HOLD:
    case ANIMSTATUS_HOLD_FRAME:
    case ANIMSTATUS_PLAY_RANGE_SYNC:
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].activeAnimId = GET_PARAM_U8(1);
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].animCurrentFrame = 0;
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].animLastFrame = ANIM_FRAME_MAX;
        g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_PLAY_ONCE_SYNC;
        break;
    case ANIMSTATUS_PLAY_ONCE_SYNC_DONE:
        g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_DEFAULT_LOOP;
        PC_INC(2);
        return 0;
    }
    return 1;
}

/*
 * Field-script opcode ANIM!: like ANIME but the animation becomes the default
 * one of the model, which keeps holding its last frame.
 */
s32 OpcodeFuncAnimEx(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("anim!", 1);
    }

    switch (g_FieldModelAnimStatus[g_CurrentEntity]) {
    case ANIMSTATUS_DEFAULT_LOOP:
    case ANIMSTATUS_DEFAULT_HOLD:
    case ANIMSTATUS_HOLD_FRAME:
    case ANIMSTATUS_PLAY_RANGE_SYNC:
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].activeAnimId = GET_PARAM_U8(1);
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].animCurrentFrame = 0;
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].animLastFrame = ANIM_FRAME_MAX;
        g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_PLAY_ONCE_SYNC;
        break;
    case ANIMSTATUS_PLAY_ONCE_SYNC_DONE:
        g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_DEFAULT_HOLD;
        g_FieldModelAnimId[g_CurrentEntity] = GET_PARAM_U8(1);
        PC_INC(2);
        return 0;
    }
    return 1;
}

/*
 * Field-script opcode CANIM: play a part of an animation, from the frame of the
 * second operand to that of the third, then return to the default animation.
 */
s32 OpcodeFuncCanim(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("canim", 3);
    }

    switch (g_FieldModelAnimStatus[g_CurrentEntity]) {
    case ANIMSTATUS_DEFAULT_LOOP:
    case ANIMSTATUS_DEFAULT_HOLD:
    case ANIMSTATUS_SCRIPTED_LOOP:
    case ANIMSTATUS_PLAY_ONCE_SYNC:
    case ANIMSTATUS_HOLD_FRAME:
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].activeAnimId = GET_PARAM_U8(1);
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].animCurrentFrame = GET_PARAM_U8(2);
        g_FieldModelAnimEndFrame[g_CurrentEntity] = GET_PARAM_U8(3);
        g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_PLAY_RANGE_SYNC;
        break;
    case ANIMSTATUS_PLAY_ONCE_SYNC_DONE:
        g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_DEFAULT_LOOP;
        PC_INC(4);
        return 0;
    }
    return 1;
}

/*
 * Field-script opcode CANM!: like CANIM but the model keeps holding the last
 * frame of the part.
 */
s32 OpcodeFuncCanmEx(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("canm!", 3);
    }

    switch (g_FieldModelAnimStatus[g_CurrentEntity]) {
    case ANIMSTATUS_DEFAULT_LOOP:
    case ANIMSTATUS_DEFAULT_HOLD:
    case ANIMSTATUS_SCRIPTED_LOOP:
    case ANIMSTATUS_PLAY_ONCE_SYNC:
    case ANIMSTATUS_HOLD_FRAME:
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].activeAnimId = GET_PARAM_U8(1);
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].animCurrentFrame = GET_PARAM_U8(2);
        g_FieldModelAnimEndFrame[g_CurrentEntity] = GET_PARAM_U8(3);
        g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_PLAY_RANGE_SYNC;
        break;
    case ANIMSTATUS_PLAY_ONCE_SYNC_DONE:
        g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_HOLD_FRAME;
        PC_INC(4);
        return 0;
    }
    return 1;
}

s32 OpcodeFuncMove(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("move", 5);
    }

    if (g_EntityToModel[g_CurrentEntity] == NO_MODEL) {
        PC_INC(6);
        return 0;
    }

    if (g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode == SMODE_WALK) {
        switch (g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionState) {
        case ACTION_RUNNING:
            return 1;
        case ACTION_DONE:
            g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_NONE;
            g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionState = ACTION_START;
            g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_DEFAULT_LOOP;
            PC_INC(6);
            return 0;
        }
    }

    g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_WALK;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionArg = 64;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionState = ACTION_START;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveEndX = FieldEventReadMemoryS16(1, 2) << 12;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveEndY = FieldEventReadMemoryS16(2, 4) << 12;
    if (g_FieldModels[g_EntityToModel[g_CurrentEntity]].activeAnimId != ANIM_WALK) {
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].activeAnimId = ANIM_WALK;
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].animCurrentFrame = 0;
    }
    g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_SCRIPTED_LOOP;
    return 1;
}

s32 OpcodeFuncFmove(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("fmove", 5);
    }

    if (g_EntityToModel[g_CurrentEntity] == NO_MODEL) {
        PC_INC(6);
        return 0;
    }

    if (g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode == SMODE_WALK) {
        switch (g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionState) {
        case ACTION_RUNNING:
            return 1;
        case ACTION_DONE:
            g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_NONE;
            g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionState = ACTION_START;
            PC_INC(6);
            return 0;
        }
    }

    g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_WALK;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionArg = 64;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionState = ACTION_START;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveEndX = FieldEventReadMemoryS16(1, 2) << 12;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveEndY = FieldEventReadMemoryS16(2, 4) << 12;
    return 1;
}

s32 OpcodeFuncJump(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("jump", 8);
    }

    if (g_EntityToModel[g_CurrentEntity] == NO_MODEL) {
        PC_INC(11);
        return 0;
    }

    if (g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode == SMODE_JUMP) {
        switch (g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionState) {
        case ACTION_RUNNING:
            return 1;
        case ACTION_DONE:
            g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_NONE;
            g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionState = ACTION_START;
            PC_INC(11);
            return 0;
        }
    }

    g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_JUMP;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionArg = 64;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionState = ACTION_START;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveEndX = FieldEventReadMemoryS16(1, 3) << 12;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveEndY = FieldEventReadMemoryS16(2, 5) << 12;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveEndI = FieldEventReadMemoryS16(3, 7);
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveSteps = FieldEventReadMemoryS16(4, 9);
    return 1;
}

s32 OpcodeFuncLader(void) {
    u8 modelId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("lader", 8);
    }

    modelId = g_EntityToModel[g_CurrentEntity];
    if (modelId == NO_MODEL) {
        PC_INC(14);
        return 0;
    }

    switch (g_FieldModels[modelId].scriptedMoveMode) {
    case SMODE_LADDER_V:
        switch (g_FieldModels[modelId].ActionState) {
        case ACTION_RUNNING:
            return 1;
        case ACTION_DONE:
            g_FieldModels[modelId].scriptedMoveMode = SMODE_NONE;
            g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionState = ACTION_START;
            PC_INC(14);
            return 0;
        }
        break;
    }

    switch (GET_PARAM_U8(11)) {
    case 0:
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_LADDER_V;
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionArg = 0;
        break;
    case 1:
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_LADDER_V;
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionArg = 1;
        break;
    case 2:
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_LADDER_H;
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionArg = 0;
        break;
    case 3:
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_LADDER_H;
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionArg = 1;
        break;
    }
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionState = ACTION_START;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveEndX = FieldEventReadMemoryS16(1, 3) << 12;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveEndY = FieldEventReadMemoryS16(2, 5) << 12;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveEndZ = FieldEventReadMemoryS16(3, 7) << 12;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveEndI = FieldEventReadMemoryS16(4, 9);
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].activeAnimId = GET_PARAM_U8(12);
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].animCurrentFrame = 0;
    g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_DEFAULT_LOOP;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].Dir = GET_PARAM_U8(13);
    return 1;
}

s32 OpcodeFuncMova(void) {
    u8 entityId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mova", 1);
    }
    entityId = GET_PARAM_U8(1);
    if (g_EntityToModel[g_CurrentEntity] == NO_MODEL || g_EntityToModel[entityId] == NO_MODEL) {
        PC_INC(2);
        return 0;
    }

    if (g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode == SMODE_WALK) {
        switch (g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionState) {
        case ACTION_RUNNING:
            g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveEndX = g_FieldModels[g_EntityToModel[entityId]].PosX;
            g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveEndY = g_FieldModels[g_EntityToModel[entityId]].PosY;
            return 1;
        case ACTION_DONE:
            g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_NONE;
            g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_DEFAULT_LOOP;
            PC_INC(2);
            return 0;
        }
    }

    g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_WALK;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionArg = 64;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionState = ACTION_START;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveEndX = g_FieldModels[g_EntityToModel[entityId]].PosX;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveEndY = g_FieldModels[g_EntityToModel[entityId]].PosY;
    if (g_FieldModels[g_EntityToModel[g_CurrentEntity]].activeAnimId != ANIM_WALK) {
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].activeAnimId = ANIM_WALK;
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].animCurrentFrame = 0;
    }
    g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_SCRIPTED_LOOP;
    return 1;
}

// Turns the model by walking towards the other one with no speed.
s32 OpcodeFuncTura(void) {
    u8 entityId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("tura", 1);
    }
    entityId = GET_PARAM_U8(1);
    if (g_EntityToModel[g_CurrentEntity] == NO_MODEL || g_EntityToModel[entityId] == NO_MODEL) {
        PC_INC(2);
        return 0;
    }

    if (g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode == SMODE_WALK) {
        switch (g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionState) {
        case ACTION_RUNNING:
        case ACTION_DONE:
            g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_NONE;
            g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveSpeed = 1024;
            g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionState = ACTION_START;
            PC_INC(2);
            return 0;
        }
    }

    g_FieldModels[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_WALK;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionArg = 1;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveSpeed = 0;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].ActionState = ACTION_START;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveEndX = g_FieldModels[g_EntityToModel[entityId]].PosX;
    g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveEndY = g_FieldModels[g_EntityToModel[entityId]].PosY;
    return 1;
}

s32 OpcodeFuncDir(void) {
    if (g_EntityToModel[g_CurrentEntity] != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("dir", 2);
        }
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].Dir = FieldEventReadMemoryU8(1, 2);
        PC_INC(3);
        return 1;
    }
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncMsped(void) {
    if (g_EntityToModel[g_CurrentEntity] != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("msped", 3);
        }
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].MoveSpeed = FieldEventReadMemoryS16(2, 2);
    }
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncAsped(void) {
    if (g_EntityToModel[g_CurrentEntity] != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("asped", 3);
        }
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].animSpeed = FieldEventReadMemoryS16(2, 2);
    }
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncGetai(void) {
    u8 entityId = GET_PARAM_U8(2);

    if (g_EntityToModel[entityId] != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("getai", 3);
        }
        FieldEventWriteMemoryS16(2, 3, g_FieldModels[g_EntityToModel[entityId]].PosI);
    }
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncGetaxy(void) {
    u8 entityId = GET_PARAM_U8(2);

    if (g_EntityToModel[entityId] != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("getaxy", 4);
        }
        FieldEventWriteMemoryS16(1, 3, (g_FieldModels[g_EntityToModel[entityId]].PosX << 4) >> 16);
        FieldEventWriteMemoryS16(2, 4, (g_FieldModels[g_EntityToModel[entityId]].PosY << 4) >> 16);
    }
    PC_INC(5);
    return 0;
}

s32 OpcodeFuncAxyzi(void) {
    u8 entityId = GET_PARAM_U8(3);

    if (g_EntityToModel[entityId] != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("axyzi", 7);
        }
        FieldEventWriteMemoryS16(1, 4, (g_FieldModels[g_EntityToModel[entityId]].PosX << 4) >> 16);
        FieldEventWriteMemoryS16(2, 5, (g_FieldModels[g_EntityToModel[entityId]].PosY << 4) >> 16);
        FieldEventWriteMemoryS16(3, 6, (g_FieldModels[g_EntityToModel[entityId]].PosZ << 4) >> 16);
        FieldEventWriteMemoryS16(4, 7, g_FieldModels[g_EntityToModel[entityId]].PosI);
    }
    PC_INC(8);
    return 0;
}

/**
 * @brief Opcode 0xA4 - **VISI** - Set model visibility
 *
 * Memory layout:
 *
 * | 0xA4 | S |
 *
 * - const UByte S: Visibility switch. 0 hides the model, non-zero shows it.
 * @details
 * Sets the visibility of the model bound to the entity currently running the
 * script. Does nothing if the entity has no model attached.
 */
s32 OpcodeFuncVisi(void) {
    if (g_EntityToModel[g_CurrentEntity] != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("show", 1);
        }
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].visible = GET_PARAM_U8(1);
    }
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncXyzi(void) {
    if (g_EntityToModel[g_CurrentEntity] != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("xyzi", 8);
        }
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].PosX = FieldEventReadMemoryS16(1, 3) << 12;
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].PosY = FieldEventReadMemoryS16(2, 5) << 12;
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].PosZ = FieldEventReadMemoryS16(3, 7) << 12;
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].PosI = FieldEventReadMemoryS16(4, 9);
    }
    PC_INC(11);
    return 1;
}

s32 OpcodeFuncXyz(void) {
    if (g_EntityToModel[g_CurrentEntity] != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("xyz", 8);
        }
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].PosX = FieldEventReadMemoryS16(1, 3) << 12;
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].PosY = FieldEventReadMemoryS16(2, 5) << 12;
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].PosZ = FieldEventReadMemoryS16(3, 7) << 12;
    }
    PC_INC(9);
    return 1;
}

s32 OpcodeFuncXyi(void) {
    if (g_EntityToModel[g_CurrentEntity] != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("xyi", 8);
        }
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].PosX = FieldEventReadMemoryS16(1, 3) << 12;
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].PosY = FieldEventReadMemoryS16(2, 5) << 12;
        g_FieldModels[g_EntityToModel[g_CurrentEntity]].PosI = FieldEventReadMemoryS16(3, 7);
    }
    PC_INC(9);
    return 1;
}

s32 OpcodeFuncMes(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mes", 2);
    }
    if (FieldDialogMessageUpdateStates(GET_PARAM_U8(1), GET_PARAM_U8(2))) {
        PC_INC(3);
        return 0;
    }
    return 1;
}

s32 OpcodeFuncWsize(void) {
    s16 x;
    s16 y;
    s16 width;
    s16 height;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wsize", 8);
    }
    x = GET_PARAM_U8(2) | (GET_PARAM_U8(3) << 8);
    y = GET_PARAM_U8(4) | (GET_PARAM_U8(5) << 8);
    width = GET_PARAM_U8(6) | (GET_PARAM_U8(7) << 8);
    height = GET_PARAM_U8(8) | (GET_PARAM_U8(9) << 8);
    FieldDialogSetSize(GET_PARAM_U8(1), x, y, width, height);
    PC_INC(10);
    return 0;
}

s32 OpcodeFuncWrow(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wrow", 2);
    }
    FieldDialogSetWindowHeight(GET_PARAM_U8(1), (GET_PARAM_U8(2) << 4) | 9);
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncWmove(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wmove", 8);
    }
    FieldDialogMove(GET_PARAM_U8(1), (s16)(GET_PARAM_U8(2) | (GET_PARAM_U8(3) << 8)),
                    (s16)(GET_PARAM_U8(4) | (GET_PARAM_U8(5) << 8)));
    PC_INC(6);
    return 0;
}

s32 OpcodeFuncWrest(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wrest", 1);
    }
    FieldWindowReset(GET_PARAM_U8(1));
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncWclse(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wclse", 1);
    }
    FieldWindowSetStateToClose(GET_PARAM_U8(1));
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncWmode(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wmode", 3);
    }
    FieldDialogSetWindowStyleCbc(GET_PARAM_U8(1), GET_PARAM_U8(2), GET_PARAM_U8(3));
    PC_INC(4);
    return 0;
}

/*
 * Field-script opcode WVSET: tie a value that the text of a window shows to a
 * variable of one of the 16-bit banks.
 */
s32 OpcodeFuncWvset(void) {
    s16 bank;
    s32 window;
    s32 index;
    s32 offset;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wvset", 4);
    }
    bank = GET_PARAM_U8(3);
    window = GET_PARAM_U8(1);
    index = GET_PARAM_U8(2);
    offset = GET_PARAM_U8(4);
    switch (bank) {
    case 2:
        FieldDialogSetValue(window, index, &g_FieldMemoryBank1[offset]);
        break;
    case 4:
        FieldDialogSetValue(window, index, &g_FieldMemoryBank2[offset]);
        break;
    case 6:
        FieldDialogSetValue(window, index, &g_FieldMapVars[offset]);
        break;
    case 7:
        FieldDialogSetValue(window, index, &g_FieldTempVars[offset]);
        break;
    default:
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugAddParseValueToPage2(s_GetDataErr, bank, 2);
        }
        FieldEventDebugError(s_BadEventArg);
        return 1;
    }
    PC_INC(5);
    return 0;
}

/**
 * @brief Opcode 0x8F - **AND** - Bitwise AND (8-bit)
 *
 * Memory layout:
 *
 * | 0x8F | D/S | Dest | Oper |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank
 * - const UByte Dest: Contains an operand of the bitwise AND and receives the
 * result.
 * - const UByte Oper: The second operand of the bitwise AND.
 * @details
 * Performs a bitwise AND operation between "Dest" and "Oper" and stores the
 * result back into "Dest". If the Source Bank is 0 then the "Oper" is the
 * operand to AND with. If the Source Bank is an 8 bit bank, then the "Oper" is
 * the address in that bank where the operand is.
 */
s32 OpcodeFuncAnd(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("and", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) & FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

/**
 * @brief Opcode 0x90 - **AND2** - Bitwise AND (16-bit)
 *
 * Memory layout:
 *
 * | 0x90 | D/S | Dest | Oper |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank, or zero if "Oper" is specified as a literal
 * value.
 * - const UByte Dest: Address containing an operand of the bitwise AND, and
 * that which receives the result.
 * - const UShort Oper: 16-bit operand of the bitwise AND, or address of the
 * second operand, if S is non-zero.
 * @details
 * Performs a bitwise AND operation between  "Dest"  and "Oper" and stores the
 * result back into  "Dest" . If the Source Bank is 0 then the "Oper" is the
 * operand to AND with. If the Source Bank is a 16-bit bank, then the "Oper" is
 * the address in that bank where the operand is.
 */
s32 OpcodeFuncAnd2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("and2", 3);
    }
    FieldEventWriteMemoryS16(1, 2, FieldEventReadMemoryS16(1, 2) & FieldEventReadMemoryS16(2, 3));
    PC_INC(5);
    return 0;
}

/**
 * @brief Opcode 0x91 - **OR** - Bitwise OR (8-bit)
 *
 * Memory layout:
 *
 * | 0x91 | D/S | Dest | Oper |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: S: Source bank
 * - const UByte Dest: Contains an operand of the bitwise OR and receives the
 * result.
 * - const UByte Oper: The second operand of the bitwise OR.
 * @details
 * Performs a bitwise OR operation between "Dest" and "Oper" and stores the
 * result back into "Dest". If the Source Bank is 0 then the "Oper" is the
 * operand to OR with. If the Source Bank
 * is an 8 bit bank, then the "Oper" is the address in that bank where
 * the operand is.
 */
s32 OpcodeFuncOr(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("or", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) | FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

/**
 * @brief Opcode 0x92 - **OR2** - Bitwise OR (16-bit)
 *
 * Memory layout:
 *
 * | 0x92 | D/S | Dest | Oper |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank, or zero if "Oper" is specified as a literal
 * value.
 * - const UByte Dest: Address containing an operand of the bitwise OR, and that
 * which receives the result.
 * - const UShort Oper: 16-bit operand of the bitwise OR, or address of the
 * second operand, if S is non-zero
 * @details
 * Performs a bitwise OR operation between  "Dest"  and "Oper" and stores the
 * result back into  "Dest" . If the Source Bank is 0 then "Oper" is the operand
 * to OR with. If the Source Bank is a 16-bit bank, then the "Oper" is the
 * address in that bank where the operand is.
 */
s32 OpcodeFuncOr2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("or2", 3);
    }
    FieldEventWriteMemoryS16(1, 2, FieldEventReadMemoryS16(1, 2) | FieldEventReadMemoryS16(2, 3));
    PC_INC(5);
    return 0;
}

/**
 * @brief Opcode 0x93 - **XOR** - Bitwise XOR (8-bit)
 *
 * Memory layout:
 *
 * | 0x93 | D/S | Dest | Oper |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank
 * - const UByte Dest: Contains an operand of the bitwise XOR and receives the
 * result.
 * - const UByte Oper: The second operand of the bitwise XOR.
 * @details
 * Performs a bitwise XOR operation between "Dest" and "Oper" and stores the
 * result back into "Dest". If the Source Bank is 0 then the Operis the operand
 * to XOR with. If the Source Bank is an 8 bit bank, then the "Oper" is the
 * address in that bank where the operand is.
 */
s32 OpcodeFuncXor(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("xor", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) ^ FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

/**
 * @brief Opcode 0x94 - **XOR2** - Bitwise XOR (16-bit)
 *
 * Memory layout:
 *
 * | 0x94 | D/S | Dest | Oper |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank, or zero if "Oper" is specified as a literal
 * value.
 * - const UByte Dest: Address containing an operand of the bitwise XOR, and
 * that which receives the result.
 * - const UShort Oper: 16-bit operand of the bitwise XOR, or address of the
 * second operand, if S is non-zero.
 * @details
 * Performs a bitwise XOR operation between  "Dest"  and "Oper" and stores the
 * result back into  "Dest" . If the Source Bank is 0 then the "Oper" is the
 * operand to XOR with. If the Source Bank is a 16-bit bank, then the "Oper" is
 * the address in that bank where the operand is.
 */
s32 OpcodeFuncXor2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("xor2", 3);
    }
    FieldEventWriteMemoryS16(1, 2, FieldEventReadMemoryS16(1, 2) ^ FieldEventReadMemoryS16(2, 3));
    PC_INC(5);
    return 0;
}

/**
 * @brief Opcode 0x85 - **PLUS** - Addition (8-bit)
 *
 * Memory layout:
 *
 * | 0x85 | D/S | Dest | Oper |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank
 * - const UByte Dest: The destination variable, to which the operand is added.
 * - const UByte Oper: The operand, added to the destination.
 * @details
 * Adds two numbers together and stores the result back into  "Dest" . The
 * result of the addition wraps around into the range of 0-255. If the Source
 * Bank is 0 then the "Oper" is added to the destination value. If the Source
 * Bank is an 8 bit bank, then the "Oper" is the address in that bank where the
 * operand is.
 */
s32 OpcodeFuncPlus(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("plus", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) + FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

/**
 * @brief Opcode 0x86 - **PLUS2** - Addition (16-bit)
 *
 * Memory layout:
 *
 * | 0x86 | D/S | Dest | Oper |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank
 * - const UByte Dest: The destination variable, to which the operand is added.
 * - const SWord Oper: The operand, added to the destination.
 * @details
 * Adds two numbers together and stores the result back into  "Dest" . The
 * result of the addition wraps around into the 16-bit range. If the Source Bank
 * is 0 then the "Oper" is added to the destination value. If the
 * Source Bank is an 16 bit bank, then the "Oper" is the address in that bank
 * where the operand is.
 */
s32 OpcodeFuncPlus2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("plus2", 3);
    }
    FieldEventWriteMemoryS16(1, 2, FieldEventReadMemoryS16(1, 2) + FieldEventReadMemoryS16(2, 3));
    PC_INC(5);
    return 0;
}

/**
 * @brief Opcode 0x87 - **MINUS** - Subtraction (8-bit)
 *
 * Memory layout:
 *
 * | 0x87 | D/S | Dest | Oper |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank
 * - const UByte Dest: The destination variable, to which the operand is
 * subtracted.
 * - const UByte Oper: The operand to be subtracted from the destination.
 * @details
 * Subtracts two numbers and stores the result back into  "Dest" . The result of
 * the subtraction wraps around into the range of 0-255. If the Source Bank is 0
 * then the "Oper" is subtracted from the destination value. If the Source Bank
 * is an 8 bit bank, then the "Oper" is the address in that bank where the
 * operand is.
 */
s32 OpcodeFuncMinus(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("minus", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) - FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

/**
 * @brief Opcode 0x88 - **MINS2** - Subtraction (16-bit)
 *
 * Memory layout:
 *
 * | 0x98 | D/S | Dest | Oper |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank
 * - const UByte Dest: The destination variable, to which the operand is
 * subtracted.
 * - const SWord Oper: The operand to be subtracted from the destination.
 * @details
 * Subtracts two numbers and stores the result back into "Dest". The result of
 * the subtraction wraps around into the 16-bit range. If the Source Bank is 0
 * then the "Oper" is subtracted from the destination value. If the Source Bank
 * is an 16 bit bank, then the "Oper" is the address in that bank where the
 * operand is.
 */
s32 OpcodeFuncMins2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mins2", 3);
    }
    FieldEventWriteMemoryS16(1, 2, FieldEventReadMemoryS16(1, 2) - FieldEventReadMemoryS16(2, 3));
    PC_INC(5);
    return 0;
}

/**
 * @brief Opcode 0x89 - **MUL** - Multiplication (8-bit)
 *
 * Memory layout:
 *
 * | 0x89 | D/S | Dest | Oper |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank
 * - const UByte Dest: The destination variable, to which the operand is
 * multiplied.
 * - const UByte Oper: The operand, which is multiplied with the destination.
 * @details
 * Multiplies two numbers together and stores the result back into "Dest". The
 * result of the Multiplication is capped at 255. If the Source Bank is 0 then
 * the the value "Oper" is multiplied with the destination value. If the Source
 * Bank is an 8 bit bank, then the "Oper" is the address in that bank where the
 * operand is.
 */
s32 OpcodeFuncMul(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mul", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) * FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

/**
 * @brief Opcode 0x8A - **MUL2** - Multiplication (16-bit)
 *
 * Memory layout:
 *
 * | 0x8A | D/S | Dest | Oper |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank
 * - const UByte Dest: The destination variable, to which the operand is
 * multiplied.
 * - const SWord Oper: The operand, which is multiplied with the destination.
 * @details
 * Multiplies two numbers together and stores the result back into "Dest". The
 * result of the Multiplication is capped at 32767. If the Source Bank is 0 then
 * the the value "Oper" is multiplied with the destination value. If the Source
 * Bank is an 8 bit bank, then the "Oper" is the address in that bank where the
 * operand is.
 */
s32 OpcodeFuncMul2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mul2", 3);
    }
    FieldEventWriteMemoryS16(1, 2, FieldEventReadMemoryS16(1, 2) * FieldEventReadMemoryS16(2, 3));
    PC_INC(5);
    return 0;
}

/**
 * @brief Opcode 0x8B - **DIV** - Division (8-bit)
 *
 * Memory layout:
 *
 * | 0x8B | D/S | Dest | Den |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank
 * - const UByte Dest: Contains the nominator of the division and receives the
 * quotient.
 * - const UByte Den: The denominator of the division.
 * @details
 * Divides "Dest" by "Den" and stores the result back into "Dest". The result of
 * the division is rounded towards zero to the nearest integer. If the Source
 * Bank is 0 then the "Den" is the denominator. If the Source Bank is an 8 bit
 * bank, then the "Den" is the address in that bank where the denominator is.
 */
s32 OpcodeFuncDiv(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("div", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) / FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

/**
 * @brief Opcode 0x8C - **DIV2** - Division (16-bit)
 *
 * Memory layout:
 *
 * | 0x8C | D/S | Dest | Den |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank
 * - const UByte Dest: Contains the nominator of the division and receives the
 * quotient.
 * - const UByte Den: The denominator of the division.
 * @details
 * Divides "Dest" by "Den" and stores the result back into "Dest". The
 * result of the division is rounded towards zero to the nearest integer. If the
 * Source Bank is 0 then the "Den" is the denominator. If the Source Bank is an
 * 8 bit bank, then the "Den" is the address in that bank where the denominator
 * is.
 */
s32 OpcodeFuncDiv2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("div2", 3);
    }
    FieldEventWriteMemoryS16(1, 2, FieldEventReadMemoryS16(1, 2) / FieldEventReadMemoryS16(2, 3));
    PC_INC(5);
    return 0;
}

/**
 * @brief Opcode 0x8D - **REMAI** - Modulus (8-bit)
 *
 * Memory layout:
 *
 * | 0x8D | D/S | Dest | Den |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank
 * - const UByte Dest: Contains the nominator of the division and receives the
 * remainder.
 * - const UByte Den: The denominator of the division.
 * @details
 * Divides "Dest" by "Den" and stores the remainder back into "Dest". If the
 * Source Bank is 0 then the "Den" is the denominator. If the Source Bank is an
 * 8 bit bank, then the "Den" is the address in that bank where the denominator
 * is.
 */
s32 OpcodeFuncRemai(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("remai", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) % FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

/**
 * @brief Opcode 0x8E - **REMA2** - Modulus (16-bit)
 *
 * Memory layout:
 *
 * | 0x8E | D/S | Dest | Den
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank
 * - const UByte Dest: Contains the nominator of the division and receives the
 * remainder.
 * - const SWord Den: The denominator of the division.
 * @details
 * Divides "Dest" by "Den" and stores the remainder back into "Dest". If the
 * Source Bank is 0 then the "Den" is the denominator. If the Source Bank is an
 * 16 bit bank, then the "Den" is the address in that bank where the denominator
 * is.
 */
s32 OpcodeFuncRema2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("rema2", 3);
    }
    FieldEventWriteMemoryS16(1, 2, FieldEventReadMemoryS16(1, 2) % FieldEventReadMemoryS16(2, 3));
    PC_INC(5);
    return 0;
}

/**
 * @brief Opcode 0x95 - **INC** - Increment (8-bit)
 *
 * Memory layout:
 *
 * | 0x95 | B | A |
 *
 * - const UByte B: Destination bank.
 * - const UByte A: Address.
 * @details
 * Increments the 8-bit value found at bank B, address A. If the value is 0xFF,
 * it will roll over to 0x00. If you specify a 16-bit bank, only the lower byte
 * will be incremented, and if the lower byte is 0xFF, the higher byte will be
 * unaffected whilst the lower byte will return to 0x00.
 */
s32 OpcodeFuncInc(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("inc", 2);
    }
    FieldEventWriteMemoryU8(2, 2, FieldEventReadMemoryU8(2, 2) + 1);
    PC_INC(3);
    return 0;
}

/**
 * @brief Opcode  0x96 - **INC2** - Increment (16-bit)
 *
 * Memory layout:
 *
 * | 0x96 | B | A |
 *
 * - const UByte B: Destination bank.
 * - const UByte A: Address.
 * @details
 * Increments the 16-bit value found at bank B, address A. If the value is
 * 0xFFFF, it will roll over to 0x0000.
 */
s32 OpcodeFuncInc2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("inc2", 3);
    }
    FieldEventWriteMemoryS16(2, 2, FieldEventReadMemoryS16(2, 2) + 1);
    PC_INC(3);
    return 0;
}

/**
 * @brief Opcode 0x97 - **DEC** - Decrement (8-bit)
 *
 * Memory layout:
 *
 * | 0x97 | B | A |
 *
 * - const UByte B: Destination bank.
 * - const UByte A: Address.
 * @details
 * Decrements the 8-bit value found at bank B, address A. If the value is
 * 0x00, it will roll over to 0xFF. If you specify a 16-bit bank, only the
 * lower byte will be decremented, and if the lower byte is 0x00, the higher
 * byte will be unaffected whilst the lower byte will return to 0xFF.
 */
s32 OpcodeFuncDec(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("dec", 2);
    }
    FieldEventWriteMemoryU8(2, 2, FieldEventReadMemoryU8(2, 2) - 1);
    PC_INC(3);
    return 0;
}

/**
 * @brief Opcode 0x98 - **DEC2** - Decrement (16-bit)
 *
 * Memory layout:
 *
 * | 0x98 | B | A |
 *
 * - const UByte B: Destination bank.
 * - const UByte A: Address.
 * @details
 * Decrements the 16-bit value found at bank B, address A. If the value is
 * 0x0000, it will roll over to 0xFFFF.
 */
s32 OpcodeFuncDec2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("dec2", 3);
    }
    FieldEventWriteMemoryS16(2, 2, FieldEventReadMemoryS16(2, 2) - 1);
    PC_INC(3);
    return 0;
}

/**
 * @brief Opcode 0x99 - **RANDM** - Random
 *
 * Memory layout:
 *
 * | 0x99 | B | A |
 *
 * - const UByte B: Destination bank.
 * - const UByte A: Destination address.
 * @details
 * Places a random 8-bit value into the destination bank and address specified.
 * If you specify a 16-bit bank, only the lower byte is randomised.
 */
s32 OpcodeFuncRandm(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("randm", 2);
    }
    FieldEventWriteMemoryU8(2, 2, rand());
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncBgon(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("bgon", 3);
    }
    g_pFieldState->backgroundLayerVisibility[FieldEventReadMemoryU8(1, 2)] |= 1 << FieldEventReadMemoryU8(2, 3);
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncBgoff(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("bgoff", 3);
    }
    g_pFieldState->backgroundLayerVisibility[FieldEventReadMemoryU8(1, 2)] &= ~(1 << FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncBgclr(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("bgclr", 3);
    }
    g_pFieldState->backgroundLayerVisibility[FieldEventReadMemoryU8(2, 2)] = 0;
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncBgrol(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("bgrol", 3);
    }
    g_pFieldState->backgroundLayerVisibility[FieldEventReadMemoryU8(2, 2)] <<= 1;
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncBgrol2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("bgrol", 3);
    }
    g_pFieldState->backgroundLayerVisibility[FieldEventReadMemoryU8(2, 2)] >>= 1;
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncPmvie(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("pmvie", 1);
    }
    switch (g_pFieldState->eventCmd) {
    case EVTCMD_LOAD_MOVIE:
        switch (g_pFieldState->movieCommandState) {
        case MOVCMD_ACTIVE:
            break;
        case MOVCMD_DONE:
            g_pFieldState->eventCmd = EVTCMD_NONE;
            g_pFieldState->movieCommandState = MOVCMD_IDLE;
            PC_INC(2);
            return 0;
        }
        break;
    case EVTCMD_NONE:
        g_pFieldState->eventCmd = EVTCMD_LOAD_MOVIE;
        g_pFieldState->eventCmdParam = GET_PARAM_U8(1);
        g_pFieldState->movieCommandState = MOVCMD_IDLE;
        break;
    }
    return 1;
}

s32 OpcodeFuncMovie(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("movie", 0);
    }
    switch (g_pFieldState->eventCmd) {
    case EVTCMD_PLAY_MOVIE:
        switch (g_pFieldState->movieCommandState) {
        case MOVCMD_ACTIVE:
            return 1;
        case MOVCMD_DONE:
            g_pFieldState->eventCmd = EVTCMD_NONE;
            g_pFieldState->movieCommandState = MOVCMD_IDLE;
            PC_INC(1);
            return 0;
        }
        break;
    case EVTCMD_NONE:
        g_pFieldState->eventCmd = EVTCMD_PLAY_MOVIE;
        g_pFieldState->movieCommandState = MOVCMD_IDLE;
        break;
    }
    return 1;
}

s32 OpcodeFuncMvief(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mvief", 2);
    }
    FieldEventWriteMemoryS16(2, 2, g_pFieldState->currentMovieFrame);
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncScr2d(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("scr2d", 5);
    }
    g_pFieldState->cameraScrollMode = SCRL_TO_COORDS_INSTANT;
    g_pFieldState->cameraScrollTargetX = FieldEventReadMemoryS16(1, 2);
    g_pFieldState->cameraScrollTargetY = FieldEventReadMemoryS16(2, 4);
    g_pFieldState->cameraScrollState = SCRLST_INIT;
    PC_INC(6);
    return 0;
}

s32 OpcodeFuncScrcc(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("scrcc", 0);
    }
    g_pFieldState->cameraScrollMode = SCRL_OFF;
    g_pFieldState->cameraScrollTargetId = g_pFieldState->pcModelId;
    g_pFieldState->cameraScrollState = SCRLST_INIT;
    PC_INC(1);
    return 0;
}

s32 OpcodeFuncScr2dc(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("scr2dc", 8);
    }
    g_pFieldState->cameraScrollMode = SCRL_TO_COORDS_SMOOTH;
    g_pFieldState->cameraScrollTargetX = FieldEventReadMemoryS16(1, 3);
    g_pFieldState->cameraScrollTargetY = FieldEventReadMemoryS16(2, 5);
    g_pFieldState->cameraScrollNumSteps = FieldEventReadMemoryS16(4, 7);
    g_pFieldState->cameraScrollState = SCRLST_INIT;
    PC_INC(9);
    return 0;
}

s32 OpcodeFuncScr2dl(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("scr2dl", 8);
    }
    g_pFieldState->cameraScrollMode = SCRL_TO_COORDS_LINEAR;
    g_pFieldState->cameraScrollTargetX = FieldEventReadMemoryS16(1, 3);
    g_pFieldState->cameraScrollTargetY = FieldEventReadMemoryS16(2, 5);
    g_pFieldState->cameraScrollNumSteps = FieldEventReadMemoryS16(4, 7);
    g_pFieldState->cameraScrollState = SCRLST_INIT;
    PC_INC(9);
    return 0;
}

s32 OpcodeFuncScrlw(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("scrlw", 0);
    }
    if (g_pFieldState->cameraScrollState == SCRLST_DONE) {
        g_pFieldState->cameraScrollState = SCRLST_INIT;
        PC_INC(1);
        return 0;
    }
    return 1;
}

s32 OpcodeFuncStpal(void) {
    RECT rect;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("stpal", 4);
    }
    rect.y = FieldEventReadMemoryU8(1, 2) + 480;
    rect.x = 0;
    rect.w = GET_PARAM_U8(4) + 1;
    rect.h = 1;
    StoreImage(&rect, (u_long*)&g_FieldPaletteBuffer[FieldEventReadMemoryU8(2, 3)][0]);
    PC_INC(5);
    return 1;
}

s32 OpcodeFuncLdpal(void) {
    RECT rect;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("ldpal", 4);
    }
    rect.y = FieldEventReadMemoryU8(2, 3) + 480;
    rect.x = 0;
    rect.w = GET_PARAM_U8(4) + 1;
    rect.h = 1;
    LoadImage(&rect, (u_long*)&g_FieldPaletteBuffer[FieldEventReadMemoryU8(1, 2)][0]);
    PC_INC(5);
    return 1;
}

s32 OpcodeFuncCppal(void) {
    s16 i, len;
    u8 src, dst;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("cppal", 4);
    }
    len = GET_PARAM_U8(4) + 1;
    src = FieldEventReadMemoryU8(1, 2);
    dst = FieldEventReadMemoryU8(2, 3);
    for (i = 0; i < len; i++) {
        g_FieldPaletteBuffer[dst][i] = g_FieldPaletteBuffer[src][i];
    }
    PC_INC(5);
    return 1;
}

s32 OpcodeFuncRtpal(void) {
    s16 rotation, end;
    s16 srcIndex, dstIndex;
    u8 src, dst;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("rtpal", 6);
    }
    end = GET_PARAM_U8(6) + 1;
    src = FieldEventReadMemoryU8(1, 3);
    dst = FieldEventReadMemoryU8(2, 4);
    rotation = FieldEventReadMemoryU8(4, 5);
    for (srcIndex = 0, dstIndex = rotation; dstIndex < end; srcIndex++, dstIndex++) {
        g_FieldPaletteBuffer[dst][dstIndex] = g_FieldPaletteBuffer[src][srcIndex];
    }
    for (srcIndex = end - rotation, dstIndex = 0; srcIndex < end; srcIndex++, dstIndex++) {
        g_FieldPaletteBuffer[dst][dstIndex] = g_FieldPaletteBuffer[src][srcIndex];
    }
    PC_INC(7);
    return 1;
}

s32 OpcodeFuncAdpal(void) {
    s16 i, count;
    s16 red, green, blue;
    s16 redDelta, greenDelta, blueDelta;
    u8 src, dst;
    u16 color;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("adpal", 8);
    }
    count = GET_PARAM_U8(9) + 1;
    src = FieldEventReadMemoryU8(1, 4);
    dst = FieldEventReadMemoryU8(2, 5);
    blueDelta = FieldEventReadMemoryU8(3, 6);
    greenDelta = FieldEventReadMemoryU8(4, 7);
    redDelta = FieldEventReadMemoryU8(5, 8);
    if (blueDelta & 0x80) {
        blueDelta ^= 0xFF00;
    }
    if (greenDelta & 0x80) {
        greenDelta ^= 0xFF00;
    }
    if (redDelta & 0x80) {
        redDelta ^= 0xFF00;
    }
    for (i = 0; i < count; i++) {
        color = g_FieldPaletteBuffer[src][i];
        red = (color & 0x1F) + redDelta;
        if (red > 31) {
            red = 31;
        }
        if (red < 0) {
            red = 0;
        }
        green = ((color >> 5) & 0x1F) + greenDelta;
        if (green > 31) {
            green = 31;
        }
        if (green < 0) {
            green = 0;
        }
        blue = ((color >> 10) & 0x1F) + blueDelta;
        if (blue > 31) {
            blue = 31;
        }
        if (blue < 0) {
            blue = 0;
        }
        g_FieldPaletteBuffer[dst][i] = (blue << 10) | (green << 5) | red | (color & 0x8000);
    }
    PC_INC(10);
    return 1;
}

s32 OpcodeFuncMppal(void) {
    s16 i, count;
    u16 red, green, blue;
    u16 redScale, greenScale, blueScale;
    u8 src, dst;
    u16 color;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mppal", 8);
    }
    count = GET_PARAM_U8(9) + 1;
    src = FieldEventReadMemoryU8(1, 4);
    dst = FieldEventReadMemoryU8(2, 5);
    blueScale = FieldEventReadMemoryU8(3, 6);
    greenScale = FieldEventReadMemoryU8(4, 7);
    redScale = FieldEventReadMemoryU8(5, 8);
    for (i = 0; i < count; i++) {
        color = g_FieldPaletteBuffer[src][i];
        if (color) {
            red = (color << 1) & 0x3E;
            red = (redScale * red) >> 7;
            green = (color >> 4) & 0x3F;
            green = (greenScale * green) >> 7;
            blue = (color >> 9) & 0x3F;
            blue = (blueScale * blue) >> 7;
            if (blue >= 32) {
                blue = 31;
            }
            if (green >= 32) {
                green = 31;
            }
            if (red >= 32) {
                red = 31;
            }
            g_FieldPaletteBuffer[dst][i] = (blue << 10) | (green << 5) | red | (color & 0x8000);
        }
    }
    PC_INC(10);
    return 1;
}
