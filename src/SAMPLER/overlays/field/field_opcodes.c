//! PSYQ=3.3 CC1=2.6.3 G=8

// Field script handlers, dispatched through g_FieldOpcodes in field_event.c.
// Each handler owns its PC. Offset 0 is the opcode, followed by its operands in little-endian order.
// During play, return 0 to keep running this entity and 1 to yield for the frame. Yielding without
// moving the PC retries the same opcode. FieldEventRunInit ignores the return value and stops at RET.

#include <game.h>
#include <libetc.h>
#include "field/field_private.h"
#include "field/field_opcodes.h"

#define GET_PARAM_U8(offset) (*(FIELD_SCRIPT_BYTES + g_FieldScriptPC[g_CurrentEntity] + (offset)))
// Read into a signed or unsigned destination. Use braces around both statements.
#define GET_PARAM_16(value, offset)                                                                                    \
    value = GET_PARAM_U8(offset);                                                                                      \
    value |= (GET_PARAM_U8((offset) + 1) << 8)
#define PARAM_16(offset) (GET_PARAM_U8(offset) | (GET_PARAM_U8((offset) + 1) << 8))

#define PC_INC(x) (g_FieldScriptPC[g_CurrentEntity] += (x))
#define PC_DEC(x) (g_FieldScriptPC[g_CurrentEntity] -= (x))

// A script request packs the priority into the high three bits and the script ID into the low five.

#define GET_PRIORITY(x) (((x) >> 5) & 0x7)
#define GET_SCRIPTID(x) ((x) & 0x1F)

// Banks of the script variables, two to a parameter byte. Each has a number for 8 and one for 16 bits. The variables of
// the map are lost when it is left. Only WVSET knows the last bank.
enum {
    BANK_CONST, // the parameter is the value
    BANK1_8,
    BANK1_16,
    BANK2_8,
    BANK2_16,
    BANK_MAP_8,
    BANK_MAP_16,
    BANK_TEMP_16
};

// The first scripts of an entity, named as the debugger prints them.
enum { SCRIPT_MAIN, SCRIPT_TALK, SCRIPT_PUSH };

// Kinds of LADER. A vertical one goes down to its end, a flipped one up: the keys are exchanged.
enum { LADDER_VERTICAL, LADDER_VERTICAL_FLIPPED, LADDER_HORIZONTAL, LADDER_HORIZONTAL_FLIPPED };

// animLastFrame of an animation that starts, so that it does not count as finished before FieldEntityAnimationUpdate
// has set the real number.
#define ANIM_FRAME_MAX 254

// ActionArg of SMODE_WALK: the walk ends when the target is nearer than this.
#define WALK_END_RANGE 64

// Text windows, in pixels
#define ROW_HEIGHT 16
#define WINDOW_BORDER 9

#define COLOR_STP 0x8000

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

// Actor, opcode and operand debug pages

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
    FieldDebugStringHex1(g_FieldScriptPriority[entityId], g_DebugMessageBuffer);
    FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
    FieldDebugStringConcat(g_DebugText, " Tg=");

    switch (g_FieldSavedScriptIds[entityId][g_FieldScriptPriority[entityId]]) {
    case SCRIPT_MAIN:
        FieldDebugStringConcat(g_DebugText, "dft");
        break;
    case SCRIPT_TALK:
        FieldDebugStringConcat(g_DebugText, "tlk");
        break;
    case SCRIPT_PUSH:
        FieldDebugStringConcat(g_DebugText, "psh");
        break;
    default:
        FieldDebugStringHex2(g_FieldSavedScriptIds[entityId][g_FieldScriptPriority[entityId]], g_DebugMessageBuffer);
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
        FieldDebugStringHex2(g_EntityToModel[entityId], g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " dir=");
        FieldDebugStringHex2(g_FieldEntityPtr[g_EntityToModel[entityId]].dir, g_DebugMessageBuffer);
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
        FieldDebugStringHex4(FROM_FIXED(g_FieldEntityPtr[g_EntityToModel[entityId]].posX), g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " Y=");
        FieldDebugStringHex4(FROM_FIXED(g_FieldEntityPtr[g_EntityToModel[entityId]].posY), g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 3, g_DebugText);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "Z=");
        FieldDebugStringHex4(FROM_FIXED(g_FieldEntityPtr[g_EntityToModel[entityId]].posZ), g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " I=");
        FieldDebugStringHex4(g_FieldEntityPtr[g_EntityToModel[entityId]].posI, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 4, g_DebugText);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "anm=");
        FieldDebugStringHex2(g_FieldEntityPtr[g_EntityToModel[entityId]].activeAnimId, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, ".");
        FieldDebugStringHex2(g_FieldEntityPtr[g_EntityToModel[entityId]].animCurrentFrame, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, ".");
        FieldDebugStringHex2(g_FieldEntityPtr[g_EntityToModel[entityId]].animLastFrame, g_DebugMessageBuffer);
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
            FieldDebugStringHex1(param, g_DebugMessageBuffer);
            FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
            FieldDebugStringConcat(g_DebugText, "=");
            FieldDebugStringHex2(GET_PARAM_U8(param), g_DebugMessageBuffer);
            FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
            if (g_DebugLevel & DEBUG_PAGE) {
                SetStrToDebugRow(DEBUG_PAGE_WORD, param, g_DebugText);
            }
            if (g_DebugLevel & DEBUG_WINDOW) {
                DebugPrintToFieldWindow(g_DebugText);
            }
        }
    }
}

inline void FieldDebugPrintValue(const char* str, s32 value, s32 digits) {
    if (!(g_DebugActorFlags & DEBUG_TRACED_ONLY) || g_DebugActorTraced[g_CurrentEntity]) {
        FieldDebugStringCopy(g_DebugText, str);
        switch (digits) {
        case 1:
            FieldDebugStringHex1(value, g_DebugMessageBuffer);
            break;
        case 2:
            FieldDebugStringHex2(value, g_DebugMessageBuffer);
            break;
        case 4:
            FieldDebugStringHex4(value, g_DebugMessageBuffer);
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

// Script operands and memory banks

// A handler selects nibble 1 through 6, high then low in each of bytes 1 through 3.
// The selector comes from the handler. Its four-bit value comes from the script.
// param gives the offset of a literal (bank 0) or an address within the selected bank.
// Bank 2 follows g_FieldMemoryBank1 in memory. WVSET alone also accepts the temporary bank.
// Keep the six cases here. An inline helper with a default return changes the jump table.
#define READ_BANK_ID(dst, nibble)                                                                                      \
    switch (nibble) {                                                                                                  \
    case 1:                                                                                                            \
        (dst) = GET_PARAM_U8(1) >> 4;                                                                                  \
        break;                                                                                                         \
    case 2:                                                                                                            \
        (dst) = GET_PARAM_U8(1) & 0xF;                                                                                 \
        break;                                                                                                         \
    case 3:                                                                                                            \
        (dst) = GET_PARAM_U8(2) >> 4;                                                                                  \
        break;                                                                                                         \
    case 4:                                                                                                            \
        (dst) = GET_PARAM_U8(2) & 0xF;                                                                                 \
        break;                                                                                                         \
    case 5:                                                                                                            \
        (dst) = GET_PARAM_U8(3) >> 4;                                                                                  \
        break;                                                                                                         \
    case 6:                                                                                                            \
        (dst) = GET_PARAM_U8(3) & 0xF;                                                                                 \
        break;                                                                                                         \
    }

static u8 FieldEventReadMemoryU8(s16 bankNibble, s16 param) {
    s32 offset;
    u8 value;
    u8 bankId;

    READ_BANK_ID(bankId, bankNibble);

    switch (bankId) {
    case BANK_CONST:
        value = GET_PARAM_U8(param);
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("G cons=", value, 2);
        }
        return value;
    case BANK1_8:
    case BANK1_16:
        offset = GET_PARAM_U8(param);
        value = g_FieldMemoryBank1[offset];
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 2);
        }
        return value;
    case BANK2_8:
    case BANK2_16:
        offset = GET_PARAM_U8(param) | LEN(g_FieldMemoryBank1);
        value = g_FieldMemoryBank1[offset];
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 2);
        }
        return value;
    case BANK_MAP_8:
    case BANK_MAP_16:
        offset = GET_PARAM_U8(param);
        value = g_FieldMapVars[offset];
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G mapv=", value, 2);
        }
        return value;
    }
    if (g_FieldDebugValueFlags & DEBUG_ANY) {
        FieldDebugPrintValue(s_GetDataErr, bankId, 2);
    }
    FieldEventDebugError(s_BadEventArg);
    return 0;
}

static void FieldEventWriteMemoryU8(s16 bankNibble, s16 param, u8 value) {
    u8 bankId;
    s32 offset;

    READ_BANK_ID(bankId, bankNibble);

    switch (bankId) {
    case BANK1_8:
    case BANK1_16:
        offset = GET_PARAM_U8(param);
        g_FieldMemoryBank1[offset] = value;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    case BANK2_8:
    case BANK2_16:
        offset = GET_PARAM_U8(param) | LEN(g_FieldMemoryBank1);
        g_FieldMemoryBank1[offset] = value;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    case BANK_MAP_8:
    case BANK_MAP_16:
        offset = GET_PARAM_U8(param);
        g_FieldMapVars[offset] = value;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S mapv=", value, 2);
        }
        return;
    }
    if (g_FieldDebugValueFlags & DEBUG_ANY) {
        FieldDebugPrintValue(s_SetDataErr, bankId, 2);
    }
    FieldEventDebugError(s_BadEventArg);
}

static s16 FieldEventReadMemoryS16(s16 bankNibble, s16 param) {
    u8 bankId;
    s32 offset;
    s16 value;

    READ_BANK_ID(bankId, bankNibble);

    switch (bankId) {
    case BANK_CONST:
        GET_PARAM_16(value, param);
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("G cons=", value, 4);
        }
        return value;
    case BANK1_16:
        offset = GET_PARAM_U8(param);
        value = g_FieldMemoryBank1[offset];
        value |= g_FieldMemoryBank1[offset + 1] << 8;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    case BANK2_16:
        offset = GET_PARAM_U8(param) | LEN(g_FieldMemoryBank1);
        value = g_FieldMemoryBank1[offset];
        value = g_FieldMemoryBank1[offset + 1] << 8; //! @bug drops the low byte
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    case BANK_MAP_16:
        offset = GET_PARAM_U8(param);
        value = g_FieldMapVars[offset];
        value |= g_FieldMapVars[offset + 1] << 8;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G mapv=", value, 4);
        }
        return value;
    }
    if (g_FieldDebugValueFlags & DEBUG_ANY) {
        FieldDebugPrintValue(s_GetDataErr, bankId, 2);
    }
    FieldEventDebugError(s_BadEventArg);
    return 0;
}

static void FieldEventWriteMemoryS16(s16 bankNibble, s16 param, s16 value) {
    u8 bankId;
    s32 offset;

    READ_BANK_ID(bankId, bankNibble);

    switch (bankId) {
    case BANK1_16:
        offset = GET_PARAM_U8(param);
        g_FieldMemoryBank1[offset] = value;
        g_FieldMemoryBank1[offset + 1] = value >> 8;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 4);
        }
        return;
    case BANK2_16:
        offset = GET_PARAM_U8(param) | LEN(g_FieldMemoryBank1);
        g_FieldMemoryBank1[offset] = value;
        g_FieldMemoryBank1[offset + 1] = value >> 8;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 4);
        }
        return;
    case BANK_MAP_16:
        offset = GET_PARAM_U8(param);
        g_FieldMapVars[offset] = value;
        g_FieldMapVars[offset + 1] = value >> 8;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S mapv=", value, 4);
        }
        return;
    }
    if (g_FieldDebugValueFlags & DEBUG_ANY) {
        FieldDebugPrintValue(s_SetDataErr, bankId, 2);
    }
    FieldEventDebugError(s_BadEventArg);
}

// Invalid instructions and frame delays

// A bad opcode yields without advancing the PC. See g_FieldOpcodes for the unused entries.
s32 OpcodeFuncBad(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugStringHex2(g_FieldCurrentOpcode, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugMessageBuffer, "???");
        DebugPrintOpcode(g_DebugMessageBuffer, 8);
        FieldDebugPageSetColor(DEBUG_PAGE_WORD, 0x7F, 0, 0);
    } else {
        FieldEventDebugError(s_BadEventCode);
    }
    return 0;
}

// 0x24  WAIT has a separate counter for each priority of each entity. A zero delay still yields once.
s32 OpcodeFuncWait(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wait", 2);
    }

    if (WAIT_COUNTER == 0) {
        GET_PARAM_16(WAIT_COUNTER, 1);
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("wait=", WAIT_COUNTER, 4);
        }
        if (WAIT_COUNTER == 0) {
            PC_INC(3);
            return 1;
        }
        return 1;
    }

    if (WAIT_COUNTER == 1) {
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("wait=", 1, 4);
        }
        WAIT_COUNTER = 0;
        PC_INC(3);
        return 0;
    }

    if (g_FieldDebugValueFlags & DEBUG_ANY) {
        FieldDebugPrintValue("wait=", WAIT_COUNTER, 4);
    }

    WAIT_COUNTER--;
    return 1;
}

// Assignments and bit operations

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

// Conditional branches

// On failure, count from the displacement itself (byte 5 or 7).

// The comparison of all IF opcodes. An unknown operator leaves the result unset.
#define CHECK_CONDITION(result, ope, a, b)                                                                             \
    switch (ope) {                                                                                                     \
    case IF_EQ:                                                                                                        \
        result = (a) == (b);                                                                                           \
        break;                                                                                                         \
    case IF_NOT_EQ:                                                                                                    \
        result = (a) != (b);                                                                                           \
        break;                                                                                                         \
    case IF_GT:                                                                                                        \
        result = (a) > (b);                                                                                            \
        break;                                                                                                         \
    case IF_LT:                                                                                                        \
        result = (a) < (b);                                                                                            \
        break;                                                                                                         \
    case IF_GTE:                                                                                                       \
        result = (a) >= (b);                                                                                           \
        break;                                                                                                         \
    case IF_LTE:                                                                                                       \
        result = (a) <= (b);                                                                                           \
        break;                                                                                                         \
    case IF_AND:                                                                                                       \
        result = (a) & (b);                                                                                            \
        break;                                                                                                         \
    case IF_XOR:                                                                                                       \
        result = (a) ^ (b);                                                                                            \
        break;                                                                                                         \
    case IF_OR:                                                                                                        \
        result = (a) | (b);                                                                                            \
        break;                                                                                                         \
    case IF_BIT:                                                                                                       \
        result = (a) & (1 << (b));                                                                                     \
        break;                                                                                                         \
    case IF_NOT_BIT:                                                                                                   \
        result = (a) & (1 << (b));                                                                                     \
        result = result < 1;                                                                                           \
        break;                                                                                                         \
    default:                                                                                                           \
        if (g_FieldDebugValueFlags & DEBUG_ANY) {                                                                      \
            FieldDebugPrintValue(s_OperatorErr, ope, 2);                                                               \
        }                                                                                                              \
        break;                                                                                                         \
    }

static inline u32 IfCheck(void) {
    u8 ope;
    u8 result;

    ope = GET_PARAM_U8(4);
    CHECK_CONDITION(result, ope, FieldEventReadMemoryU8(1, 2), FieldEventReadMemoryU8(2, 3));
    return result;
}

s32 OpcodeFuncIf(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("if", 5);
    }
    if (IfCheck()) {
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("if=O", 0, 0);
        }
        PC_INC(6);
    } else {
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("if=X", 0, 0);
        }
        PC_INC(GET_PARAM_U8(5) + 5);
    }
    return 0;
}

// Original bug: IF2 truncates bitwise results to u8, losing bits 8 through 15.
static inline u32 If2CheckSigned(void) {
    u8 ope;
    u8 result;

    ope = GET_PARAM_U8(6);
    CHECK_CONDITION(result, ope, FieldEventReadMemoryS16(1, 2), FieldEventReadMemoryS16(2, 4));
    return result;
}

// 0x16  IF2 compares signed 16-bit operands.
s32 OpcodeFuncIf2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("if2", 7);
    }
    if (If2CheckSigned() != 0) {
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("if=O", 0, 0);
        }
        PC_INC(8);
    } else {
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("if=X", 0, 0);
        }
        PC_INC(GET_PARAM_U8(7) + 7);
    }
    return 0;
}

// 0x30/0x31/0x32  KEY!, KEYON and KEYOF test held, newly pressed and newly released buttons on controller 1.
s32 OpcodeFuncKey(void) {
    u16 keys;
    u16 param;

    switch (g_FieldCurrentOpcode) {
    case OPCODE_KEY:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("key!", 3);
        }
        keys = g_FieldStatePtr->activeKeys;
        break;
    case OPCODE_KEYON:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("key+", 3);
        }
        keys = g_FieldStatePtr->pressedKeys;
        break;
    case OPCODE_KEYOF:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("key-", 3);
        }
        keys = g_FieldStatePtr->releasedKeys;
        break;
    }

    GET_PARAM_16(param, 1);
    if (g_FieldDebugValueFlags & DEBUG_ANY) {
        FieldDebugPrintValue(s_KeyNow, keys, 4);
        FieldDebugPrintValue(s_KeyCheck, param, 4);
    }
    if (keys & param) {
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("key=O", 0, 0);
        }
        PC_INC(4);
    } else {
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue("key=X", 0, 0);
        }
        PC_INC(GET_PARAM_U8(3) + 3);
    }
    return 0;
}

// Script requests and returns

// 0x01/0x02/0x03  REQ, REQSW and REQEW select an entity in byte 1 and a priority and script ID in byte 2.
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
        FieldDebugPrintValue(g_DebugMessageBuffer, scriptId, 2);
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
                    FieldDebugPrintValue(s_ReqewWait, 0, 0);
                }
                return 1;
            case SYNC_DONE:
                if (g_FieldDebugValueFlags & DEBUG_ANY) {
                    FieldDebugPrintValue(s_ReqewEnd, 0, 0);
                }
                g_FieldScriptSyncState[target][priority] = SYNC_NONE;
                g_FieldScriptSyncWaitEntity[target][priority] = NO_ENTITY;
                PC_INC(3);
                return 0;
            }
        }
        break;
    }

    //! @bug a request of lower importance takes over at once too. RET only looks for scripts of still lower importance,
    //! so the interrupted one stays behind until a later request of higher importance than its own has ended.
    if (g_FieldScriptPriority[target] < priority) {
        g_FieldSavedScriptIds[target][priority] = scriptId;
        g_SavedFieldScriptPC[target][g_FieldScriptPriority[target]] = g_FieldScriptPC[target];

        extrasHeaderSize = (s16)(g_FieldScripts->numExtras * 4);
        scriptOffset = scriptId * 2;
        entityDataSize = target * ENTITY_SCRIPTS_SIZE;

        // The names of the entities take 8 bytes each; a product does not match
        GET_FIELD_SCRIPT_OFFSET(g_FieldScriptPC[target], scriptOffset,
                                entityDataSize + (g_FieldScripts->numEntities << 3), extrasHeaderSize);

        g_FieldScriptPriority[target] = priority;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue(s_ReqSend, 0, 0);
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
                FieldDebugPrintValue(s_ReqSkip, 0, 0);
            }
            return 0;
        case OPCODE_REQSW:
        case OPCODE_REQEW:
            if (g_FieldDebugValueFlags & DEBUG_ANY) {
                FieldDebugPrintValue(s_ReqwBusy, 0, 0);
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
        entityDataSize = target * ENTITY_SCRIPTS_SIZE;

        // The names of the entities take 8 bytes each; a product does not match
        GET_FIELD_SCRIPT_OFFSET(g_FieldScriptPC[target], scriptOffset,
                                entityDataSize + (g_FieldScripts->numEntities << 3), extrasHeaderSize);

        g_FieldScriptPriority[target] = priority;
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue(s_ReqSend, 0, 0);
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
    u16 (*savedPC)[NUM_SCRIPT_PRIORITIES];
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

        // The addresses spelled out: indexes into the arrays do not match
        activePcSlot = (u16*)((entity * sizeof(*fieldScriptPC)) + (u_long)fieldScriptPC);
        loopSavedRow = (u16*)((entity * sizeof(*savedPC)) + (u_long)savedPC);
        nextPc = loopSavedRow[g_FieldScriptPriority[entity]];

        *activePcSlot = nextPc;
        scriptPc = nextPc;
    }

    g_SavedFieldScriptPC[g_CurrentEntity][g_FieldScriptPriority[g_CurrentEntity]] = 0;
    if (g_FieldDebugValueFlags & DEBUG_ANY) {
        FieldDebugPrintValue("ret=", g_FieldScriptPriority[g_CurrentEntity], 2);
    }
    return 0;
}

// Relative jumps

// BACK and LBACK count from the opcode and yield. SKIP and LSKIP count from byte 1 and continue.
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
    GET_PARAM_16(param, 1);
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
    GET_PARAM_16(param, 1);
    PC_INC(param + 1);
    return 0;
}

// Field transitions and battles

// 0x60 MJUMP encodes four little-endian words (map, X, Y, triangle) and a direction byte.
// Leave the PC on the instruction until the field loop acknowledges the change.
s32 OpcodeFuncMjump(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mjump", 8);
    }

    switch (g_FieldStatePtr->eventCmd) {
    case EVTCMD_NONE:
        g_FieldStatePtr->eventCmd = EVTCMD_FIELD_MAP_CHANGE;
        g_FieldStatePtr->eventCmdState = EVTCMDST_IDLE;
        GET_PARAM_16(g_FieldStatePtr->eventCmdParam, 1);
        GET_PARAM_16(g_FieldStatePtr->pcPosX, 3);
        GET_PARAM_16(g_FieldStatePtr->pcPosY, 5);
        GET_PARAM_16(g_FieldStatePtr->pcPosI, 7);
        g_FieldStatePtr->pcDirection = GET_PARAM_U8(9);
        return 1;
    case EVTCMD_FIELD_MAP_CHANGE:
        if (g_FieldStatePtr->eventCmdState == EVTCMDST_DONE) {
            PC_INC(10);
            g_FieldStatePtr->eventCmd = EVTCMD_NONE;
            return 0;
        }
    }
    return 1;
}

s32 OpcodeFuncBatle(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("batle", 3);
    }

    if (g_FieldStatePtr->eventCmd != EVTCMD_NONE && g_FieldStatePtr->eventCmd != EVTCMD_ENTERING_BATTLE) {
        return 1;
    }
    if (g_FieldStatePtr->eventCmd == EVTCMD_NONE) {
        g_FieldStatePtr->eventCmd = EVTCMD_ENTERING_BATTLE;
        g_FieldStatePtr->eventCmdParam = FieldEventReadMemoryS16(2, 2);
        g_FieldStatePtr->eventCmdState = EVTCMDST_IDLE;
        g_FieldEventReinit = 1;
        return 1;
    }
    if (g_FieldStatePtr->eventCmd == EVTCMD_ENTERING_BATTLE && g_FieldStatePtr->eventCmdState == EVTCMDST_DONE) {
        PC_INC(4);
        g_FieldStatePtr->eventCmd = EVTCMD_NONE;
        g_FieldStatePtr->eventCmdState = EVTCMDST_IDLE;
        return 0;
    }
    return 1;
}

inline // Music and sound commands

    void FieldEventClearAkaoStruct(void) {
    s32 i;
    AkaoCmd* cmd;

    cmd = &g_AkaoCmd;
    cmd->opcode = 0;
    for (i = 0; i < 6; i++) {
        cmd->params[i] = 0;
    }
}

// AKAO selects the sound command in byte 4. The fifth argument uses nibble 6, skipping nibble 5.
s32 OpcodeFuncAkao(void) {
    s32 opcode; // the assignment without it does not match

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

// Offset of a block with music or a tutorial.
static inline u32 GetExtraBlockOffset(s16 extraId) {
    u8* entry;
    u32 offset;

    entry = extraId * 4 + g_FieldScripts->numEntities * ENTITY_NAME_SIZE + FIELD_SCRIPT_BYTES;
    offset = entry[sizeof(FieldScriptHeader)];
    offset |= entry[sizeof(FieldScriptHeader) + 1] << 8;
    offset |= entry[sizeof(FieldScriptHeader) + 2] << 16;
    offset |= entry[sizeof(FieldScriptHeader) + 3] << 24;
    return offset;
}

// The parameter is the number of one of the extra blocks of the field file, which has to be music.
static s32 SetAndApplyAkao(void) {
    g_AkaoCmd.params[0] = (u_long)g_FieldScripts + GetExtraBlockOffset(GET_PARAM_U8(1));
    AkaoExec();
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncScrlo(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("scrlo", 1);
    }
    g_FieldStatePtr->scrloSet = GET_PARAM_U8(1);
    PC_INC(2);
    return 0;
}

// Player control and field state

// 0x33  UC locks player control with 1 and releases it with 0.
s32 OpcodeFuncUc(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("uc", 1);
    }
    g_FieldStatePtr->characterLock = GET_PARAM_U8(1);
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncMpdsp(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mpdsp", 1);
    }
    g_FieldStatePtr->mapDisplayDisabled = GET_PARAM_U8(1);
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncMvcam(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mvcam", 1);
    }
    g_FieldStatePtr->movieCamDisabled = GET_PARAM_U8(1);
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncGmovr(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("gmovr", 0);
    }
    g_FieldStatePtr->eventCmd = EVTCMD_GAME_OVER;
    g_FieldStatePtr->eventCmdState = EVTCMDST_IDLE;
    return 1;
}

// 0xBF  CC gives control to the requested entity if it has a model.
s32 OpcodeFuncCc(void) {
    u8 entityId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("cc", 1);
    }
    entityId = GET_PARAM_U8(1);
    if (g_EntityToModel[entityId] != NO_MODEL) {
        g_FieldStatePtr->pcModelId = g_EntityToModel[entityId];
    }
    PC_INC(2);
    return 0;
}

// Model assignment and animation

// 0xA1  CHAR assigns the next model slot to this entity. The operand sets the unread charId.
s32 OpcodeFuncChar(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("char", 1);
    }
    g_EntityToModel[g_CurrentEntity] = g_FieldModelCount++;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].charId = GET_PARAM_U8(1);
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].visible = 1;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].activeAnimId = ANIM_STAND;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].entityId = g_CurrentEntity;
    PC_INC(2);
    return 0;
}

// 0xA2  DFANM sets the default loop and releases a held frame.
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

// 0xA3  ANIME waits for playback to finish, then restores the default loop.
s32 OpcodeFuncAnime(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("anime", 1);
    }
    if (g_FieldDebugValueFlags & DEBUG_ANY) {
        FieldDebugPrintValue(s_AnimStatus, g_FieldModelAnimStatus[g_CurrentEntity], 2);
    }

    switch (g_FieldModelAnimStatus[g_CurrentEntity]) {
    case ANIMSTATUS_DEFAULT_LOOP:
    case ANIMSTATUS_DEFAULT_HOLD:
    case ANIMSTATUS_HOLD_FRAME:
    case ANIMSTATUS_PLAY_RANGE_SYNC:
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].activeAnimId = GET_PARAM_U8(1);
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].animCurrentFrame = 0;
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].animLastFrame = ANIM_FRAME_MAX;
        g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_PLAY_ONCE_SYNC;
        break;
    case ANIMSTATUS_PLAY_ONCE_SYNC_DONE:
        g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_DEFAULT_LOOP;
        PC_INC(2);
        return 0;
    }
    return 1;
}

// 0xBA  ANIM! makes the new animation the default and holds its last frame.
s32 OpcodeFuncAnimEx(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("anim!", 1);
    }

    switch (g_FieldModelAnimStatus[g_CurrentEntity]) {
    case ANIMSTATUS_DEFAULT_LOOP:
    case ANIMSTATUS_DEFAULT_HOLD:
    case ANIMSTATUS_HOLD_FRAME:
    case ANIMSTATUS_PLAY_RANGE_SYNC:
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].activeAnimId = GET_PARAM_U8(1);
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].animCurrentFrame = 0;
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].animLastFrame = ANIM_FRAME_MAX;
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

// 0xBB  CANIM plays the range from operand 2 to operand 3.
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
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].activeAnimId = GET_PARAM_U8(1);
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].animCurrentFrame = GET_PARAM_U8(2);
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

// 0xBC  CANM! holds the last frame of the requested range.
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
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].activeAnimId = GET_PARAM_U8(1);
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].animCurrentFrame = GET_PARAM_U8(2);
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

// Movement, facing and model coordinates

s32 OpcodeFuncMove(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("move", 5);
    }

    if (g_EntityToModel[g_CurrentEntity] == NO_MODEL) {
        PC_INC(6);
        return 0;
    }

    if (g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode == SMODE_WALK) {
        switch (g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionState) {
        case ACTION_RUNNING:
            return 1;
        case ACTION_DONE:
            g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_NONE;
            g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionState = ACTION_START;
            g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_DEFAULT_LOOP;
            PC_INC(6);
            return 0;
        }
    }

    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_WALK;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionArg = WALK_END_RANGE;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionState = ACTION_START;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveEndX = TO_FIXED(FieldEventReadMemoryS16(1, 2));
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveEndY = TO_FIXED(FieldEventReadMemoryS16(2, 4));
    if (g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].activeAnimId != ANIM_WALK) {
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].activeAnimId = ANIM_WALK;
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].animCurrentFrame = 0;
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

    if (g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode == SMODE_WALK) {
        switch (g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionState) {
        case ACTION_RUNNING:
            return 1;
        case ACTION_DONE:
            g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_NONE;
            g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionState = ACTION_START;
            PC_INC(6);
            return 0;
        }
    }

    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_WALK;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionArg = WALK_END_RANGE;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionState = ACTION_START;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveEndX = TO_FIXED(FieldEventReadMemoryS16(1, 2));
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveEndY = TO_FIXED(FieldEventReadMemoryS16(2, 4));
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

    if (g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode == SMODE_JUMP) {
        switch (g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionState) {
        case ACTION_RUNNING:
            return 1;
        case ACTION_DONE:
            g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_NONE;
            g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionState = ACTION_START;
            PC_INC(11);
            return 0;
        }
    }

    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_JUMP;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionArg = 64; // not used by a jump
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionState = ACTION_START;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveEndX = TO_FIXED(FieldEventReadMemoryS16(1, 3));
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveEndY = TO_FIXED(FieldEventReadMemoryS16(2, 5));
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveEndI = FieldEventReadMemoryS16(3, 7);
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveSteps = FieldEventReadMemoryS16(4, 9);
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

    switch (g_FieldEntityPtr[modelId].scriptedMoveMode) {
    case SMODE_LADDER_V:
        switch (g_FieldEntityPtr[modelId].actionState) {
        case ACTION_RUNNING:
            return 1;
        case ACTION_DONE:
            g_FieldEntityPtr[modelId].scriptedMoveMode = SMODE_NONE;
            g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionState = ACTION_START;
            PC_INC(14);
            return 0;
        }
        break;
    }

    switch (GET_PARAM_U8(11)) {
    case LADDER_VERTICAL:
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_LADDER_V;
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionArg = 0;
        break;
    case LADDER_VERTICAL_FLIPPED:
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_LADDER_V;
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionArg = 1;
        break;
    //! @bug nothing handles SMODE_LADDER_H, neither above nor in FieldEntityMovementUpdate: the opcode never ends
    case LADDER_HORIZONTAL:
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_LADDER_H;
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionArg = 0;
        break;
    case LADDER_HORIZONTAL_FLIPPED:
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_LADDER_H;
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionArg = 1;
        break;
    }
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionState = ACTION_START;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveEndX = TO_FIXED(FieldEventReadMemoryS16(1, 3));
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveEndY = TO_FIXED(FieldEventReadMemoryS16(2, 5));
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveEndZ = TO_FIXED(FieldEventReadMemoryS16(3, 7));
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveEndI = FieldEventReadMemoryS16(4, 9);
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].activeAnimId = GET_PARAM_U8(12);
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].animCurrentFrame = 0;
    g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_DEFAULT_LOOP;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].dir = GET_PARAM_U8(13);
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

    if (g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode == SMODE_WALK) {
        switch (g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionState) {
        case ACTION_RUNNING:
            g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveEndX =
                g_FieldEntityPtr[g_EntityToModel[entityId]].posX;
            g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveEndY =
                g_FieldEntityPtr[g_EntityToModel[entityId]].posY;
            return 1;
        case ACTION_DONE:
            g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_NONE;
            g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_DEFAULT_LOOP;
            PC_INC(2);
            return 0;
        }
    }

    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_WALK;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionArg = WALK_END_RANGE;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionState = ACTION_START;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveEndX = g_FieldEntityPtr[g_EntityToModel[entityId]].posX;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveEndY = g_FieldEntityPtr[g_EntityToModel[entityId]].posY;
    if (g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].activeAnimId != ANIM_WALK) {
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].activeAnimId = ANIM_WALK;
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].animCurrentFrame = 0;
    }
    g_FieldModelAnimStatus[g_CurrentEntity] = ANIMSTATUS_SCRIPTED_LOOP;
    return 1;
}

// Turns the model by walking towards the other one with no speed. A speed set by MSPED is lost.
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

    if (g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode == SMODE_WALK) {
        switch (g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionState) {
        case ACTION_RUNNING:
        case ACTION_DONE:
            g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_NONE;
            g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveSpeed = 1024;
            g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionState = ACTION_START;
            PC_INC(2);
            return 0;
        }
    }

    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].scriptedMoveMode = SMODE_WALK;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionArg = 1;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveSpeed = 0;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].actionState = ACTION_START;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveEndX = g_FieldEntityPtr[g_EntityToModel[entityId]].posX;
    g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveEndY = g_FieldEntityPtr[g_EntityToModel[entityId]].posY;
    return 1;
}

s32 OpcodeFuncDir(void) {
    if (g_EntityToModel[g_CurrentEntity] != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("dir", 2);
        }
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].dir = FieldEventReadMemoryU8(1, 2);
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
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].moveSpeed = FieldEventReadMemoryS16(2, 2);
    }
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncAsped(void) {
    if (g_EntityToModel[g_CurrentEntity] != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("asped", 3);
        }
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].animSpeed = FieldEventReadMemoryS16(2, 2);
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
        FieldEventWriteMemoryS16(2, 3, g_FieldEntityPtr[g_EntityToModel[entityId]].posI);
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
        FieldEventWriteMemoryS16(1, 3, FROM_FIXED(g_FieldEntityPtr[g_EntityToModel[entityId]].posX));
        FieldEventWriteMemoryS16(2, 4, FROM_FIXED(g_FieldEntityPtr[g_EntityToModel[entityId]].posY));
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
        FieldEventWriteMemoryS16(1, 4, FROM_FIXED(g_FieldEntityPtr[g_EntityToModel[entityId]].posX));
        FieldEventWriteMemoryS16(2, 5, FROM_FIXED(g_FieldEntityPtr[g_EntityToModel[entityId]].posY));
        FieldEventWriteMemoryS16(3, 6, FROM_FIXED(g_FieldEntityPtr[g_EntityToModel[entityId]].posZ));
        FieldEventWriteMemoryS16(4, 7, g_FieldEntityPtr[g_EntityToModel[entityId]].posI);
    }
    PC_INC(8);
    return 0;
}

// 0xA4  VISI shows the model only for a value of 1.
s32 OpcodeFuncVisi(void) {
    if (g_EntityToModel[g_CurrentEntity] != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("show", 1);
        }
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].visible = GET_PARAM_U8(1);
    }
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncXyzi(void) {
    if (g_EntityToModel[g_CurrentEntity] != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("xyzi", 8);
        }
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].posX = TO_FIXED(FieldEventReadMemoryS16(1, 3));
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].posY = TO_FIXED(FieldEventReadMemoryS16(2, 5));
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].posZ = TO_FIXED(FieldEventReadMemoryS16(3, 7));
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].posI = FieldEventReadMemoryS16(4, 9);
    }
    PC_INC(11);
    return 1;
}

s32 OpcodeFuncXyz(void) {
    if (g_EntityToModel[g_CurrentEntity] != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("xyz", 8);
        }
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].posX = TO_FIXED(FieldEventReadMemoryS16(1, 3));
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].posY = TO_FIXED(FieldEventReadMemoryS16(2, 5));
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].posZ = TO_FIXED(FieldEventReadMemoryS16(3, 7));
    }
    PC_INC(9);
    return 1;
}

s32 OpcodeFuncXyi(void) {
    if (g_EntityToModel[g_CurrentEntity] != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("xyi", 8);
        }
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].posX = TO_FIXED(FieldEventReadMemoryS16(1, 3));
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].posY = TO_FIXED(FieldEventReadMemoryS16(2, 5));
        g_FieldEntityPtr[g_EntityToModel[g_CurrentEntity]].posI = FieldEventReadMemoryS16(3, 7);
    }
    PC_INC(9);
    return 1;
}

// Dialogue and windows

s32 OpcodeFuncMes(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mes", 2);
    }
    if (DialogUpdateMessage(GET_PARAM_U8(1), GET_PARAM_U8(2))) {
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
    x = PARAM_16(2);
    y = PARAM_16(4);
    width = PARAM_16(6);
    height = PARAM_16(8);
    DialogSetPosAndSize(GET_PARAM_U8(1), x, y, width, height);
    PC_INC(10);
    return 0;
}

s32 OpcodeFuncWrow(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wrow", 2);
    }
    DialogSetHeight(GET_PARAM_U8(1), GET_PARAM_U8(2) * ROW_HEIGHT + WINDOW_BORDER);
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncWmove(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wmove", 8);
    }
    DialogMove(GET_PARAM_U8(1), PARAM_16(2), PARAM_16(4));
    PC_INC(6);
    return 0;
}

s32 OpcodeFuncWrest(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wrest", 1);
    }
    DialogReset(GET_PARAM_U8(1));
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncWclse(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wclse", 1);
    }
    DialogClose(GET_PARAM_U8(1));
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncWmode(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wmode", 3);
    }
    DialogSetStyleAndFlags(GET_PARAM_U8(1), GET_PARAM_U8(2), GET_PARAM_U8(3));
    PC_INC(4);
    return 0;
}

// 0x56  WVSET binds a window value to a 16-bit variable. This demo never displays these values.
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
    case BANK1_16:
        DialogSetValue(window, index, &g_FieldMemoryBank1[offset]);
        break;
    case BANK2_16:
        DialogSetValue(window, index, &g_FieldMemoryBank2[offset]);
        break;
    case BANK_MAP_16:
        DialogSetValue(window, index, &g_FieldMapVars[offset]);
        break;
    case BANK_TEMP_16:
        DialogSetValue(window, index, &g_FieldTempVars[offset]);
        break;
    default:
        if (g_FieldDebugValueFlags & DEBUG_ANY) {
            FieldDebugPrintValue(s_GetDataErr, bank, 2);
        }
        FieldEventDebugError(s_BadEventArg);
        return 1;
    }
    PC_INC(5);
    return 0;
}

// Arithmetic and bitwise operations

// Binary operations take the destination bank in the high nibble and the source bank in the low one.
// The next bytes hold the destination address and the source operand. Unary operations use only
// the low nibble for the destination bank. An 8-bit write to a 16-bit bank leaves the high byte intact.

// 0x8F  AND  Dest &= Oper, 8 bits
s32 OpcodeFuncAnd(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("and", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) & FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

// 0x90  AND2  Dest &= Oper, 16 bits
s32 OpcodeFuncAnd2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("and2", 3);
    }
    FieldEventWriteMemoryS16(1, 2, FieldEventReadMemoryS16(1, 2) & FieldEventReadMemoryS16(2, 3));
    PC_INC(5);
    return 0;
}

// 0x91  OR  Dest |= Oper, 8 bits
s32 OpcodeFuncOr(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("or", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) | FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

// 0x92  OR2  Dest |= Oper, 16 bits
s32 OpcodeFuncOr2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("or2", 3);
    }
    FieldEventWriteMemoryS16(1, 2, FieldEventReadMemoryS16(1, 2) | FieldEventReadMemoryS16(2, 3));
    PC_INC(5);
    return 0;
}

// 0x93  XOR  Dest ^= Oper, 8 bits
s32 OpcodeFuncXor(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("xor", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) ^ FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

// 0x94  XOR2  Dest ^= Oper, 16 bits
s32 OpcodeFuncXor2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("xor2", 3);
    }
    FieldEventWriteMemoryS16(1, 2, FieldEventReadMemoryS16(1, 2) ^ FieldEventReadMemoryS16(2, 3));
    PC_INC(5);
    return 0;
}

// 0x85  PLUS  Dest += Oper, 8 bits, wraps around
s32 OpcodeFuncPlus(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("plus", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) + FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

// 0x86  PLUS2  Dest += Oper, 16 bits, wraps around
s32 OpcodeFuncPlus2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("plus2", 3);
    }
    FieldEventWriteMemoryS16(1, 2, FieldEventReadMemoryS16(1, 2) + FieldEventReadMemoryS16(2, 3));
    PC_INC(5);
    return 0;
}

// 0x87  MINUS  Dest -= Oper, 8 bits, wraps around
s32 OpcodeFuncMinus(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("minus", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) - FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

// 0x88  MINS2  Dest -= Oper, 16 bits, wraps around
s32 OpcodeFuncMins2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mins2", 3);
    }
    FieldEventWriteMemoryS16(1, 2, FieldEventReadMemoryS16(1, 2) - FieldEventReadMemoryS16(2, 3));
    PC_INC(5);
    return 0;
}

// 0x89  MUL  Dest *= Oper, 8 bits, wraps around
s32 OpcodeFuncMul(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mul", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) * FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

// 0x8A  MUL2  Dest *= Oper, 16 bits, wraps around
s32 OpcodeFuncMul2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mul2", 3);
    }
    FieldEventWriteMemoryS16(1, 2, FieldEventReadMemoryS16(1, 2) * FieldEventReadMemoryS16(2, 3));
    PC_INC(5);
    return 0;
}

// 0x8B  DIV  Dest /= Oper, 8 bits, rounded towards 0
s32 OpcodeFuncDiv(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("div", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) / FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

// 0x8C  DIV2  Dest /= Oper, 16 bits, signed, rounded towards 0
s32 OpcodeFuncDiv2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("div2", 3);
    }
    FieldEventWriteMemoryS16(1, 2, FieldEventReadMemoryS16(1, 2) / FieldEventReadMemoryS16(2, 3));
    PC_INC(5);
    return 0;
}

// 0x8D  REMAI  Dest %= Oper, 8 bits
s32 OpcodeFuncRemai(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("remai", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(1, 2) % FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

// 0x8E  REMA2  Dest %= Oper, 16 bits, signed
s32 OpcodeFuncRema2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("rema2", 3);
    }
    FieldEventWriteMemoryS16(1, 2, FieldEventReadMemoryS16(1, 2) % FieldEventReadMemoryS16(2, 3));
    PC_INC(5);
    return 0;
}

// 0x95  INC  Dest++, 8 bits, wraps around
s32 OpcodeFuncInc(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("inc", 2);
    }
    FieldEventWriteMemoryU8(2, 2, FieldEventReadMemoryU8(2, 2) + 1);
    PC_INC(3);
    return 0;
}

// 0x96  INC2  Dest++, 16 bits, wraps around
s32 OpcodeFuncInc2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("inc2", 3);
    }
    FieldEventWriteMemoryS16(2, 2, FieldEventReadMemoryS16(2, 2) + 1);
    PC_INC(3);
    return 0;
}

// 0x97  DEC  Dest--, 8 bits, wraps around
s32 OpcodeFuncDec(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("dec", 2);
    }
    FieldEventWriteMemoryU8(2, 2, FieldEventReadMemoryU8(2, 2) - 1);
    PC_INC(3);
    return 0;
}

// 0x98  DEC2  Dest--, 16 bits, wraps around
s32 OpcodeFuncDec2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("dec2", 3);
    }
    FieldEventWriteMemoryS16(2, 2, FieldEventReadMemoryS16(2, 2) - 1);
    PC_INC(3);
    return 0;
}

// 0x99  RANDM  a random byte into Dest
s32 OpcodeFuncRandm(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("randm", 2);
    }
    FieldEventWriteMemoryU8(2, 2, rand());
    PC_INC(3);
    return 0;
}

// Background groups

s32 OpcodeFuncBgon(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("bgon", 3);
    }
    g_FieldStatePtr->backgroundGroupStates[FieldEventReadMemoryU8(1, 2)] |= 1 << FieldEventReadMemoryU8(2, 3);
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncBgoff(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("bgoff", 3);
    }
    g_FieldStatePtr->backgroundGroupStates[FieldEventReadMemoryU8(1, 2)] &= ~(1 << FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncBgclr(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("bgclr", 3);
    }
    g_FieldStatePtr->backgroundGroupStates[FieldEventReadMemoryU8(2, 2)] = 0;
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncBgrol(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("bgrol", 3);
    }
    g_FieldStatePtr->backgroundGroupStates[FieldEventReadMemoryU8(2, 2)] <<= 1;
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncBgrol2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("bgrol", 3);
    }
    g_FieldStatePtr->backgroundGroupStates[FieldEventReadMemoryU8(2, 2)] >>= 1;
    PC_INC(3);
    return 0;
}

// Movie playback

s32 OpcodeFuncPmvie(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("pmvie", 1);
    }
    switch (g_FieldStatePtr->eventCmd) {
    case EVTCMD_LOAD_MOVIE:
        switch (g_FieldStatePtr->eventCmdState) {
        case EVTCMDST_ACTIVE:
            break;
        case EVTCMDST_DONE:
            g_FieldStatePtr->eventCmd = EVTCMD_NONE;
            g_FieldStatePtr->eventCmdState = EVTCMDST_IDLE;
            PC_INC(2);
            return 0;
        }
        break;
    case EVTCMD_NONE:
        g_FieldStatePtr->eventCmd = EVTCMD_LOAD_MOVIE;
        g_FieldStatePtr->eventCmdParam = GET_PARAM_U8(1);
        g_FieldStatePtr->eventCmdState = EVTCMDST_IDLE;
        break;
    }
    return 1;
}

s32 OpcodeFuncMovie(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("movie", 0);
    }
    switch (g_FieldStatePtr->eventCmd) {
    case EVTCMD_PLAY_MOVIE:
        switch (g_FieldStatePtr->eventCmdState) {
        case EVTCMDST_ACTIVE:
            return 1;
        case EVTCMDST_DONE:
            g_FieldStatePtr->eventCmd = EVTCMD_NONE;
            g_FieldStatePtr->eventCmdState = EVTCMDST_IDLE;
            PC_INC(1);
            return 0;
        }
        break;
    case EVTCMD_NONE:
        g_FieldStatePtr->eventCmd = EVTCMD_PLAY_MOVIE;
        g_FieldStatePtr->eventCmdState = EVTCMDST_IDLE;
        break;
    }
    return 1;
}

s32 OpcodeFuncMvief(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mvief", 2);
    }
    FieldEventWriteMemoryS16(2, 2, g_FieldStatePtr->currentMovieFrame);
    PC_INC(3);
    return 0;
}

// Camera scrolling

s32 OpcodeFuncScr2d(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("scr2d", 5);
    }
    g_FieldStatePtr->cameraScrollMode = SCRL_TO_COORDS_INSTANT;
    g_FieldStatePtr->cameraScrollTargetX = FieldEventReadMemoryS16(1, 2);
    g_FieldStatePtr->cameraScrollTargetY = FieldEventReadMemoryS16(2, 4);
    g_FieldStatePtr->cameraScrollState = SCRLST_INIT;
    PC_INC(6);
    return 0;
}

s32 OpcodeFuncScrcc(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("scrcc", 0);
    }
    g_FieldStatePtr->cameraScrollMode = SCRL_OFF;
    g_FieldStatePtr->cameraScrollTargetId = g_FieldStatePtr->pcModelId;
    g_FieldStatePtr->cameraScrollState = SCRLST_INIT;
    PC_INC(1);
    return 0;
}

s32 OpcodeFuncScr2dc(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("scr2dc", 8);
    }
    g_FieldStatePtr->cameraScrollMode = SCRL_TO_COORDS_SMOOTH;
    g_FieldStatePtr->cameraScrollTargetX = FieldEventReadMemoryS16(1, 3);
    g_FieldStatePtr->cameraScrollTargetY = FieldEventReadMemoryS16(2, 5);
    g_FieldStatePtr->cameraScrollNumSteps = FieldEventReadMemoryS16(4, 7);
    g_FieldStatePtr->cameraScrollState = SCRLST_INIT;
    PC_INC(9);
    return 0;
}

s32 OpcodeFuncScr2dl(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("scr2dl", 8);
    }
    g_FieldStatePtr->cameraScrollMode = SCRL_TO_COORDS_LINEAR;
    g_FieldStatePtr->cameraScrollTargetX = FieldEventReadMemoryS16(1, 3);
    g_FieldStatePtr->cameraScrollTargetY = FieldEventReadMemoryS16(2, 5);
    g_FieldStatePtr->cameraScrollNumSteps = FieldEventReadMemoryS16(4, 7);
    g_FieldStatePtr->cameraScrollState = SCRLST_INIT;
    PC_INC(9);
    return 0;
}

s32 OpcodeFuncScrlw(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("scrlw", 0);
    }
    if (g_FieldStatePtr->cameraScrollState == SCRLST_DONE) {
        g_FieldStatePtr->cameraScrollState = SCRLST_INIT;
        PC_INC(1);
        return 0;
    }
    return 1;
}

// Palette transfers and colour operations

// StoreImage reads a row of VRAM into RAM. LoadImage sends it back. Lengths encode count minus one.
s32 OpcodeFuncStpal(void) {
    RECT rect;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("stpal", 4);
    }
    rect.y = FieldEventReadMemoryU8(1, 2) + PALETTE_VRAM_Y;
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
    rect.y = FieldEventReadMemoryU8(2, 3) + PALETTE_VRAM_Y;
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

// Each colour packs three 5-bit channels beneath COLOR_STP. Unlike PREVIEWS, a colour
// that becomes zero stays transparent, even when the source was visible.
#define COLOR_CHANNEL_MAX 0x1F

#define SIGN_EXTEND(delta)                                                                                             \
    if (delta & 0x80) {                                                                                                \
        delta ^= 0xFF00;                                                                                               \
    }
#define CLAMP_COLOR(color)                                                                                             \
    if (color > COLOR_CHANNEL_MAX) {                                                                                   \
        color = COLOR_CHANNEL_MAX;                                                                                     \
    }                                                                                                                  \
    if (color < 0) {                                                                                                   \
        color = 0;                                                                                                     \
    }
#define LIMIT_COLOR(color)                                                                                             \
    if (color >= COLOR_CHANNEL_MAX + 1) {                                                                              \
        color = COLOR_CHANNEL_MAX;                                                                                     \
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
    SIGN_EXTEND(blueDelta);
    SIGN_EXTEND(greenDelta);
    SIGN_EXTEND(redDelta);
    for (i = 0; i < count; i++) {
        color = g_FieldPaletteBuffer[src][i];
        red = (color & COLOR_CHANNEL_MAX) + redDelta;
        CLAMP_COLOR(red);
        green = ((color >> 5) & COLOR_CHANNEL_MAX) + greenDelta;
        CLAMP_COLOR(green);
        blue = ((color >> 10) & COLOR_CHANNEL_MAX) + blueDelta;
        CLAMP_COLOR(blue);
        g_FieldPaletteBuffer[dst][i] = (blue << 10) | (green << 5) | red | (color & COLOR_STP);
    }
    PC_INC(10);
    return 1;
}

// Multiplies the colours of a palette, 64 leaves them as they are. Colour 0 is transparent and stays out.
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
            // The 0x3F mask also takes the top bit of the preceding component.
            green = (color >> 4) & 0x3F;
            green = (greenScale * green) >> 7;
            blue = (color >> 9) & 0x3F;
            blue = (blueScale * blue) >> 7;
            LIMIT_COLOR(blue);
            LIMIT_COLOR(green);
            LIMIT_COLOR(red);
            g_FieldPaletteBuffer[dst][i] = (blue << 10) | (green << 5) | red | (color & COLOR_STP);
        }
    }
    PC_INC(10);
    return 1;
}
