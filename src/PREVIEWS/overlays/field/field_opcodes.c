//! PSYQ=3.3 CC1=2.6.3 COMM=true

// Field script handlers, dispatched through g_FieldOpcodes in field_event.c.
// Each handler owns its PC. Offset 0 is the opcode, followed by its operands in little-endian order.
// During play, return 0 to keep running this entity and 1 to yield for the frame. Yielding without
// moving the PC retries the same opcode. FieldEventRunInit ignores the return value and stops at RET.

#include <game.h>
#include <libetc.h>
#include "field/field_private.h"
#include <field/field_opcodes.h>

#define GET_PARAM_U8(offset) (*(FIELD_SCRIPT_BYTES + g_FieldScriptPC[g_CurrentEntity] + (offset)))
// Read into a signed or unsigned destination. Use braces around both statements.
#define GET_PARAM_16(value, offset)                                                                                    \
    value = GET_PARAM_U8(offset);                                                                                      \
    value |= (GET_PARAM_U8((offset) + 1) << 8)
#define PARAM_16(offset) (GET_PARAM_U8(offset) | (GET_PARAM_U8((offset) + 1) << 8))

// The model of the entity whose script runs
#define THIS_MODEL_ID g_EntityToModel[g_CurrentEntity]
#define THIS_MODEL ENTITY_MODEL(g_CurrentEntity)

#define PC_INC(x) (g_FieldScriptPC[g_CurrentEntity] += (x))
#define PC_DEC(x) (g_FieldScriptPC[g_CurrentEntity] -= (x))

// A script request packs the priority into the high three bits and the script ID into the low five.

#define GET_PRIORITY(x) (((x) >> 5) & 0x7)
#define GET_SCRIPTID(x) ((x) & 0x1F)

// The bit goes through two 16 bit variables; "mask |= 1 << charId" only matches in one of the three places.
#define ADD_PARTY_MEMBER(slot, charId)                                                                                 \
    FIELD_PARTY(slot) = charId;                                                                                        \
    if (charId != CHAR_EMPTY) {                                                                                        \
        u16 mask;                                                                                                      \
        u16 bit;                                                                                                       \
        bit = charId;                                                                                                  \
        mask = Savemap.phs_visibility_mask;                                                                            \
        bit = 1 << bit;                                                                                                \
        mask |= bit;                                                                                                   \
        Savemap.phs_visibility_mask = mask;                                                                            \
    }

#ifdef NO_EVENT_DEBUGGER
#define FieldEventDebugError(message)
#endif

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

// REQ skips a busy priority. REQSW waits for a free slot, even if a higher-priority script
// delays execution. REQEW waits for completion. An unclaimed REQEW result blocks immediate
// dispatch in all three modes.
enum { REQUEST_NO_WAIT = 1, REQUEST_WAIT_START, REQUEST_WAIT_END };

// Direction parameter of the turn opcodes, named as the debugger prints it. TURN_RIGHT makes the angle larger.
enum { TURN_RIGHT, TURN_LEFT, TURN_SHORTEST };

// These do not wait for the end of the animation. Each shares its function with one that does: ANIME1 (0xA3),
// ANIM!2 (0xBA), CANIM2 (0xBB) and CANM!2 (0xBC).
#define OPCODE_ANIME2 0xAE
#define OPCODE_ANIM_EX1 0xAF
#define OPCODE_CANIM1 0xB0
#define OPCODE_CANM_EX1 0xB1

// In the high byte of the keys of KEY!, KEYON and KEYOF: the keys as the player has set them, not the buttons
#define KEY_MAPPED 2

// All five save banks are indexed from memory_bank_1. The bank number here runs from 1 to 5,
// separate from the FieldBank selectors that encode the access width.
#define SAVE_BANK_SIZE LEN(Savemap.memory_bank_1)
#define SAVE_BANK_OFFSET(number) (((number) - 1) * SAVE_BANK_SIZE)
#define SAVE_BANKS_SIZE (5 * SAVE_BANK_SIZE)

#define COLOR_STP 0x8000

// Axes of SHAKE and channels of CHMST
enum { SHAKE_X = 1, SHAKE_Y = 2 };
enum { CHMST_MUSIC = 1, CHMST_SOUND = 2 };

// Kinds of LADER. On the flipped ones the keys are exchanged.
enum { LADDER_VERTICAL, LADDER_VERTICAL_FLIPPED, LADDER_HORIZONTAL, LADDER_HORIZONTAL_FLIPPED };

#define GET_CHAR_ENTITY(entityId, charId)                                                                              \
    if (charId == CHAR_EMPTY) {                                                                                        \
        entityId = NO_ENTITY;                                                                                          \
    } else {                                                                                                           \
        entityId = g_CharIdToEntity[charId];                                                                           \
    }

// SPCAL (0x0F) dispatches on byte 1. Its debug inventory commands walk the full 9-bit item ID space.
#define DEBUG_ITEM_ID_COUNT 512
enum {
    SPECIAL_ARROW = 0xF5,
    SPECIAL_GET_CHAR_NAME,
    SPECIAL_GET_MSG_SPEED,
    SPECIAL_SET_MSG_SPEED,
    SPECIAL_FILL_MATERIA,
    SPECIAL_FILL_ITEMS,
    SPECIAL_BATTLE_LOCK,
    SPECIAL_MOVIE_LOCK,
    SPECIAL_SET_CHAR_NAME,
    SPECIAL_RESET_GLOBALS,
    SPECIAL_CLEAR_ITEMS
};

static u32 IfCheck(void);
static u32 If2CheckSigned(void);
static u32 If2CheckUnsigned(void);
static s32 FieldEventRequest(s16 type, u8 target, u8 priority, u8 scriptId);
static s32 FieldMoveToEntityUpdate(u8 entityId);
static s32 FieldEventSetDirByEntityId(s16 entityId);
static s32 FieldEntityTurnToEntity(s16 entityId);
static void FieldEventRectClear(RECT* rect);
static s32 KeyCheck(u16 keys);
static u32 GetExtraBlockOffset(s16 extraId); // music or tutorial
static s32 SetAndApplyAkao(void);
static void PartyReplace(u8* newParty);
static void PartyFromBank2ToSave(s32 changed);
static void PartyRemove(u8* party, u8* toRemove);
static void PartyAdd(u8* party, u8* toAdd);
static s32 FieldEventJoinUpdate(s16 entityId, s16 numSteps);
static s32 FieldEventSplitUpdate(s16 entityId, s16 x, s16 y, u8 direction, s16 numSteps);
static s32 FieldEventSplitJoinEndMove(s16 entityId);
static void FieldEventSplitJoinSetTurn(s16 entityId, u8 startDirection, u8 endDirection);
static s32 FieldEventSplitJoinEndTurn(s16 entityId);
static void FieldEventSplitJoinSetMove(s16 entityId, s16 x, s16 y, s16 numSteps, s16 copyPcPos);

#ifndef NO_EVENT_DEBUGGER
char g_FieldDebugWordLabel[8] = "Word:";
#endif
u8 g_RandomTable[256] = {
    177, 202, 238, 108, 90,  113, 46,  85,  214, 0,   204, 153, 144, 107, 125, 235, 79,  160, 7,   172, 223, 138,
    86,  158, 241, 154, 99,  117, 17,  145, 163, 184, 148, 115, 247, 84,  217, 110, 114, 192, 244, 128, 222, 185,
    187, 141, 102, 38,  208, 54,  225, 233, 112, 220, 205, 47,  74,  103, 93,  210, 96,  181, 157, 127, 69,  55,
    80,  68,  120, 4,   25,  44,  239, 253, 100, 129, 3,   218, 149, 76,  122, 11,  173, 31,  186, 221, 62,  249,
    215, 26,  41,  248, 24,  179, 32,  246, 209, 94,  52,  146, 123, 36,  67,  136, 151, 212, 15,  53,  170, 131,
    104, 39,  168, 213, 190, 250, 20,  49,  175, 16,  13,  216, 106, 206, 35,  97,  243, 61,  164, 8,   51,  227,
    169, 56,  230, 147, 29,  28,  240, 14,  135, 89,  101, 130, 188, 255, 254, 126, 143, 193, 30,  245, 203, 73,
    2,   50,  9,   196, 142, 198, 43,  64,  167, 23,  118, 59,  22,  42,  200, 251, 178, 88,  165, 21,  174, 37,
    207, 70,  199, 72,  180, 10,  63,  201, 6,   133, 81,  137, 98,  77,  18,  140, 234, 162, 152, 75,  121, 111,
    92,  71,  48,  27,  231, 197, 34,  156, 232, 150, 58,  228, 124, 224, 105, 161, 183, 5,   57,  116, 1,   159,
    189, 195, 132, 252, 119, 134, 19,  78,  191, 242, 83,  91,  237, 33,  139, 109, 194, 65,  182, 219, 60,  211,
    40,  236, 45,  226, 155, 166, 66,  82,  87,  95,  229, 171, 176, 12,
};

u8 g_WindowReplaceBank[NUM_WINDOWS][NUM_WINDOW_PARAMS];
#ifndef NO_EVENT_DEBUGGER
char g_DebugText[32];
char g_DebugMessageBuffer[288];
#endif
u16 g_SplitJoinOrigMoveSpeed[24]; // by model
u8 g_EntityForSplitJoin;
u8 g_FieldSavedScriptIds[MAX_ENTITIES][NUM_SCRIPT_PRIORITIES];
#ifndef NO_EVENT_DEBUGGER
u8 g_DebugActorTraced[MAX_ENTITIES];
#endif
s16 g_LockedMovieFrame;

// The event debugger, up to FieldDebugPrintValue

#define ACTOR_PAGE_ON (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE))
// One finished row of DebugUpdateActor: into the page and into the window, whichever are on
#define SHOW_ROW(row)                                                                                                  \
    if (ACTOR_PAGE_ON) {                                                                                               \
        SetStrToDebugRow(pageId, row, g_DebugText);                                                                    \
    }                                                                                                                  \
    if (g_DebugActorFlags & DEBUG_WINDOW) {                                                                            \
        DebugPrintToFieldWindow(g_DebugText);                                                                          \
    }
#define SHOW_ROW_COLOR(row, color)                                                                                     \
    if (ACTOR_PAGE_ON) {                                                                                               \
        SetStrToDebugRow(pageId, row, g_DebugText);                                                                    \
        SetDebugStrRowColor(pageId, row, color);                                                                       \
    }                                                                                                                  \
    if (g_DebugActorFlags & DEBUG_WINDOW) {                                                                            \
        DebugPrintToFieldWindow(g_DebugText);                                                                          \
    }

// Actor, opcode and operand debug pages

#ifndef NO_EVENT_DEBUGGER
void DebugUpdateActor(s16 pageId, s16 entityId) {
    if (pageId == DEBUG_PAGE_ACTOR) {
        if (!(g_DebugActorFlags & DEBUG_TRACED_ONLY) || g_DebugActorTraced[entityId]) {
            g_DebugLastActor = entityId;
            if (g_DebugActorTraced[entityId]) {
                FieldDebugPageSetColor(DEBUG_PAGE_ACTOR, 127, 1, 127);
            } else {
                FieldDebugPageSetColor(DEBUG_PAGE_ACTOR, 7, 15, 31);
            }
            FieldDebugStringCopy(g_DebugText, g_FieldDebugActorLabel);
        } else {
            return;
        }
    } else {
        FieldDebugStringCopy(g_DebugText, "ctrl:");
    }

    FieldDebugStringConcat(g_DebugText, GET_ENTITY_NAME(entityId));
    SHOW_ROW(0);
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

    SHOW_ROW(1);

    if (g_EntityToModel[entityId] == NO_MODEL) {
        if (g_EntityToLine[entityId] == g_EntityToModel[entityId]) {
            FieldDebugStringCopy(g_DebugText, "Abst");
            if (ACTOR_PAGE_ON) {
                SetDebugStrRowColor(pageId, 2, 6);
            }
        } else {
            FieldDebugStringCopy(g_DebugText, "line=");
            FieldDebugStringHex2(g_EntityToLine[entityId], g_DebugMessageBuffer);
            FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
            if (g_FieldLines[g_EntityToLine[entityId]].isActive) {
                FieldDebugStringConcat(g_DebugText, " on");
            } else {
                FieldDebugStringConcat(g_DebugText, " off");
            }
            if (ACTOR_PAGE_ON) {
                SetDebugStrRowColor(pageId, 2, 3);
            }
        }
    } else {
        FieldDebugStringCopy(g_DebugText, "man=");
        FieldDebugStringHex2(g_EntityToModel[entityId], g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " dir=");
        FieldDebugStringHex2(ENTITY_MODEL(entityId).dir, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (ACTOR_PAGE_ON) {
            SetDebugStrRowColor(pageId, 2, 2);
        }
    }
    SHOW_ROW(2);

    if (g_EntityToModel[entityId] != NO_MODEL) {
        FieldDebugStringCopy(g_DebugText, "X=");
        FieldDebugStringHex4(FROM_FIXED(ENTITY_MODEL(entityId).posX), g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " Y=");
        FieldDebugStringHex4(FROM_FIXED(ENTITY_MODEL(entityId).posY), g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        SHOW_ROW_COLOR(3, 1);
        FieldDebugStringCopy(g_DebugText, "Z=");
        FieldDebugStringHex4(FROM_FIXED(ENTITY_MODEL(entityId).posZ), g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " I=");
        FieldDebugStringHex4(ENTITY_MODEL(entityId).posI, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        SHOW_ROW(4);
        FieldDebugStringHex1(g_FieldModelAnimStatus[g_EntityToModel[entityId]], g_DebugText);
        FieldDebugStringConcat(g_DebugText, "am");
        FieldDebugStringHex2(ENTITY_MODEL(entityId).activeAnimId, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, ".");
        FieldDebugStringHex4(ENTITY_MODEL(entityId).animCurrentFrame, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, ".");
        FieldDebugStringHex2(ENTITY_MODEL(entityId).animLastFrame, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        SHOW_ROW_COLOR(5, 7);
        if (ENTITY_MODEL(entityId).visible) {
            FieldDebugStringCopy(g_DebugText, "V");
        } else {
            FieldDebugStringCopy(g_DebugText, ".");
        }
        if (ENTITY_MODEL(entityId).talkOff) {
            FieldDebugStringConcat(g_DebugText, ".");
        } else {
            FieldDebugStringConcat(g_DebugText, "T");
        }
        if (ENTITY_MODEL(entityId).solidOff) {
            FieldDebugStringConcat(g_DebugText, ".");
        } else {
            FieldDebugStringConcat(g_DebugText, "S");
        }
        FieldDebugStringConcat(g_DebugText, ":TR");
        FieldDebugStringHex2(ENTITY_MODEL(entityId).talkRange, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, ".SR");
        FieldDebugStringHex2(ENTITY_MODEL(entityId).solidRange, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        SHOW_ROW(6);
        FieldDebugStringCopy(g_DebugText, "MS");
        FieldDebugStringHex4(ENTITY_MODEL(entityId).moveSpeed, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " AS");
        FieldDebugStringHex4(ENTITY_MODEL(entityId).animSpeed, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        SHOW_ROW_COLOR(7, 7);
    } else if (g_EntityToLine[entityId] != g_EntityToModel[entityId]) {
        FieldDebugStringCopy(g_DebugText, "AX");
        FieldDebugStringHex4(g_FieldLines[g_EntityToLine[entityId]].pos.x1, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " AY");
        FieldDebugStringHex4(g_FieldLines[g_EntityToLine[entityId]].pos.y1, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        SHOW_ROW(3);
        FieldDebugStringCopy(g_DebugText, "AZ");
        FieldDebugStringHex4(g_FieldLines[g_EntityToLine[entityId]].pos.z1, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        SHOW_ROW(4);
        FieldDebugStringCopy(g_DebugText, "BX");
        FieldDebugStringHex4(g_FieldLines[g_EntityToLine[entityId]].pos.x2, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " BY");
        FieldDebugStringHex4(g_FieldLines[g_EntityToLine[entityId]].pos.y2, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        SHOW_ROW(5);
        FieldDebugStringCopy(g_DebugText, "BZ");
        FieldDebugStringHex4(g_FieldLines[g_EntityToLine[entityId]].pos.z2, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        SHOW_ROW(6);
        SetStrToDebugRow(pageId, 7, "");
    } else if (ACTOR_PAGE_ON) {
        SetStrToDebugRow(pageId, 3, "");
        SetStrToDebugRow(pageId, 4, "");
        SetStrToDebugRow(pageId, 5, "");
        SetStrToDebugRow(pageId, 6, "");
        SetStrToDebugRow(pageId, 7, "");
    }
    if (pageId != DEBUG_PAGE_ACTOR) {
        FieldDebugStringCopy(g_DebugText, "SX");
        FieldDebugStringHex4(g_CameraScrollX, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " SY");
        FieldDebugStringHex4(g_CameraScrollY, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        SHOW_ROW_COLOR(8, 3);
        FieldDebugStringCopy(g_DebugText, "B-R    X=");
        FieldDebugStringHex4(g_WalkmeshTriangles[g_FieldEntity[g_FieldState.pcModelId].posI * 3].vx,
                             g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        SHOW_ROW_COLOR(9, 2);
        FieldDebugStringCopy(g_DebugText, "Y=");
        FieldDebugStringHex4(g_WalkmeshTriangles[g_FieldEntity[g_FieldState.pcModelId].posI * 3].vy,
                             g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " Z=");
        FieldDebugStringHex4(g_WalkmeshTriangles[g_FieldEntity[g_FieldState.pcModelId].posI * 3].vz,
                             g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        SHOW_ROW(10);
        FieldDebugStringCopy(g_DebugText, "R-G    X=");
        FieldDebugStringHex4(g_WalkmeshTriangles[g_FieldEntity[g_FieldState.pcModelId].posI * 3 + 1].vx,
                             g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        SHOW_ROW_COLOR(11, 4);
        FieldDebugStringCopy(g_DebugText, "Y=");
        FieldDebugStringHex4(g_WalkmeshTriangles[g_FieldEntity[g_FieldState.pcModelId].posI * 3 + 1].vy,
                             g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " Z=");
        FieldDebugStringHex4(g_WalkmeshTriangles[g_FieldEntity[g_FieldState.pcModelId].posI * 3 + 1].vz,
                             g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        SHOW_ROW(12);
        FieldDebugStringCopy(g_DebugText, "G-B    X=");
        FieldDebugStringHex4(g_WalkmeshTriangles[g_FieldEntity[g_FieldState.pcModelId].posI * 3 + 2].vx,
                             g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        SHOW_ROW_COLOR(13, 3);
        FieldDebugStringCopy(g_DebugText, "Y=");
        FieldDebugStringHex4(g_WalkmeshTriangles[g_FieldEntity[g_FieldState.pcModelId].posI * 3 + 2].vy,
                             g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " Z=");
        FieldDebugStringHex4(g_WalkmeshTriangles[g_FieldEntity[g_FieldState.pcModelId].posI * 3 + 2].vz,
                             g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        SHOW_ROW(14);
        FieldDebugStringCopy(g_DebugText, "Offset X=");
        FieldDebugStringHex4(ENTITY_MODEL(entityId).offsetX, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        SHOW_ROW_COLOR(15, 2);
        FieldDebugStringCopy(g_DebugText, "Y=");
        FieldDebugStringHex4(ENTITY_MODEL(entityId).offsetY, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " Z=");
        FieldDebugStringHex4(ENTITY_MODEL(entityId).offsetZ, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        SHOW_ROW(16);
        FieldDebugStringCopy(g_DebugText, "SF");
        FieldDebugStringHex4(Savemap.memory_bank_1[0] | (Savemap.memory_bank_1[1] << 8), g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_FieldStatePtr->characterLock) {
            if (g_CharacterLock) {
                FieldDebugStringConcat(g_DebugText, ".");
            } else {
                FieldDebugStringConcat(g_DebugText, "/");
            }
        } else if (g_CharacterLock) {
            FieldDebugStringConcat(g_DebugText, "+");
        } else {
            FieldDebugStringConcat(g_DebugText, "*");
        }
        FieldDebugStringConcat(g_DebugText, "B");
        FieldDebugStringHex1(Savemap.partyID[0], g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringHex1(Savemap.partyID[1], g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringHex1(Savemap.partyID[2], g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_FieldStatePtr->battlesDisabled) {
            FieldDebugStringConcat(g_DebugText, ">");
        } else {
            FieldDebugStringConcat(g_DebugText, "*");
        }
        SHOW_ROW_COLOR(17, 6);
        FieldDebugStringCopy(g_DebugText, "DP ");
        FieldDebugStringHex4((u_long)g_FieldModelDataEnd >> 16, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " ");
        FieldDebugStringHex4((u_long)g_FieldModelDataEnd & 0xFFFF, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_FieldMusicLock) {
            FieldDebugStringConcat(g_DebugText, "M");
        }
        if (ACTOR_PAGE_ON) {
            SetStrToDebugRow(pageId, 18, g_DebugText);
            if (g_FieldModelDataEnd >= (u8*)FIELD_LOAD_BUFFER) {
                if (Savemap.memory_bank_1[PLAY_FRAMES] & 0x10) {
                    SetDebugStrRowColor(pageId, 18, 5);
                } else {
                    SetDebugStrRowColor(pageId, 18, 3);
                }
            }
            // This always replaces the colour set above: how much is left below FIELD_LOAD_BUFFER
            if (g_FieldModelDataEnd >= (u8*)0x801AE000) {
                SetDebugStrRowColor(pageId, 18, 5);
            } else if (g_FieldModelDataEnd >= (u8*)0x801AB000) {
                SetDebugStrRowColor(pageId, 18, 4);
            } else if (g_FieldModelDataEnd >= (u8*)0x801A8000) {
                SetDebugStrRowColor(pageId, 18, 1);
            } else if (g_FieldModelDataEnd >= (u8*)0x801A4000) {
                SetDebugStrRowColor(pageId, 18, 3);
            } else if (g_FieldModelDataEnd >= (u8*)0x801A0000) {
                SetDebugStrRowColor(pageId, 18, 2);
            } else if (g_FieldModelDataEnd >= (u8*)0x80198000) {
                SetDebugStrRowColor(pageId, 18, 0);
            } else {
                SetDebugStrRowColor(pageId, 18, 7);
            }
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringHex1(FIELD_PARTY(0), g_DebugMessageBuffer);
        FieldDebugStringCopy(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringHex1(FIELD_PARTY(1), g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringHex1(FIELD_PARTY(2), g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (Savemap.phs_visibility_mask & (1 << CHAR_CLOUD)) {
            FieldDebugStringConcat(g_DebugText, "C");
        } else {
            FieldDebugStringConcat(g_DebugText, ".");
        }
        if (Savemap.phs_visibility_mask & (1 << CHAR_BARRET)) {
            FieldDebugStringConcat(g_DebugText, "B");
        } else {
            FieldDebugStringConcat(g_DebugText, ".");
        }
        if (Savemap.phs_visibility_mask & (1 << CHAR_TIFA)) {
            FieldDebugStringConcat(g_DebugText, "T");
        } else {
            FieldDebugStringConcat(g_DebugText, ".");
        }
        if (Savemap.phs_visibility_mask & (1 << CHAR_AERITH)) {
            FieldDebugStringConcat(g_DebugText, "E");
        } else {
            FieldDebugStringConcat(g_DebugText, ".");
        }
        if (Savemap.phs_visibility_mask & (1 << CHAR_RED)) {
            FieldDebugStringConcat(g_DebugText, "R");
        } else {
            FieldDebugStringConcat(g_DebugText, ".");
        }
        if (Savemap.phs_visibility_mask & (1 << CHAR_YUFFIE)) {
            FieldDebugStringConcat(g_DebugText, "Y");
        } else {
            FieldDebugStringConcat(g_DebugText, ".");
        }
        if (Savemap.phs_visibility_mask & (1 << CHAR_CAITSITH)) {
            FieldDebugStringConcat(g_DebugText, "K");
        } else {
            FieldDebugStringConcat(g_DebugText, ".");
        }
        if (Savemap.phs_visibility_mask & (1 << CHAR_VINCENT)) {
            FieldDebugStringConcat(g_DebugText, "V");
        } else {
            FieldDebugStringConcat(g_DebugText, ".");
        }
        if (Savemap.phs_visibility_mask & (1 << CHAR_CID)) {
            FieldDebugStringConcat(g_DebugText, "D");
        } else {
            FieldDebugStringConcat(g_DebugText, ".");
        }
        if (Savemap.phs_visibility_mask & (1 << CHAR_YOUNGCLOUD)) {
            FieldDebugStringConcat(g_DebugText, "U");
        } else {
            FieldDebugStringConcat(g_DebugText, ".");
        }
        if (Savemap.phs_visibility_mask & (1 << CHAR_SEPHIROTH)) {
            FieldDebugStringConcat(g_DebugText, "F");
        } else {
            FieldDebugStringConcat(g_DebugText, ".");
        }
        SHOW_ROW_COLOR(19, 0);
    }
}

// Shows the name of the opcode and the first numParams bytes behind its number.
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

void FieldDebugPrintValue(const char* str, s32 value, s32 digits) {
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
        if (g_DebugLevel & DEBUG_PAGE) {
            AddStrNextDebugRow(DEBUG_PAGE_VALUES, g_DebugText);
        }
        if (g_DebugLevel & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
    }
}
#endif

// Script operands and memory banks

// A handler selects nibble 1 through 6, high then low in each of bytes 1 through 3.
// The selector comes from the handler. Its four-bit value comes from the script.
// param gives the offset of a literal (bank 0) or an address within the selected bank.
// In SET2, the high nibble of byte 1 selects the destination bank for the address at byte 2.
// The low nibble selects the source bank for the operand at byte 3.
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
    u8 value;
    u8 bankId;

    READ_BANK_ID(bankId, bankNibble);

    switch (bankId) {
    case BANK_CONST:
        value = GET_PARAM_U8(param);
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G cons=", value, 2);
        }
        return value;
    case BANK1_8:
    case BANK1_16: {
        s32 offset = GET_PARAM_U8(param);
        value = Savemap.memory_bank_1[offset];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 2);
        }
        return value;
    }
    case BANK2_8:
    case BANK2_16: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(2);
        value = Savemap.memory_bank_1[offset];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 2);
        }
        return value;
    }
    case BANK3_8:
    case BANK3_16: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(3);
        value = Savemap.memory_bank_1[offset];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 2);
        }
        return value;
    }
    case BANK4_8:
    case BANK4_16: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(4);
        value = Savemap.memory_bank_1[offset];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 2);
        }
        return value;
    }
    case BANK5_8:
    case BANK5_16: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(5);
        value = Savemap.memory_bank_1[offset];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 2);
        }
        return value;
    }
    case BANK_MAP_8:
    case BANK_MAP_16: {
        s32 offset = GET_PARAM_U8(param);
        value = g_FieldMapVars[offset];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G mapv=", value, 2);
        }
        return value;
    }
    }
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("G data err=", bankId, 2);
    }
    FieldEventDebugError("Bad Event arg!");
    return 0;
}

static void FieldEventWriteMemoryU8(s16 bankNibble, s16 param, u8 value) {
    u8 bankId;

    READ_BANK_ID(bankId, bankNibble);

    switch (bankId) {
    case BANK1_8:
    case BANK1_16: {
        s32 offset = GET_PARAM_U8(param);
        Savemap.memory_bank_1[offset] = value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK2_8:
    case BANK2_16: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(2);
        Savemap.memory_bank_1[offset] = value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK3_8:
    case BANK3_16: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(3);
        Savemap.memory_bank_1[offset] = value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK4_8:
    case BANK4_16: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(4);
        Savemap.memory_bank_1[offset] = value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK5_8:
    case BANK5_16: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(5);
        Savemap.memory_bank_1[offset] = value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK_MAP_8:
    case BANK_MAP_16: {
        s32 offset = GET_PARAM_U8(param);
        g_FieldMapVars[offset] = value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S mapv=", value, 2);
        }
        return;
    }
    }
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("S data err=", bankId, 2);
    }
    FieldEventDebugError("Bad Event arg!");
}

static s16 FieldEventReadMemoryS16(s16 bankNibble, s16 param) {
    u8 bankId;
    s16 value;

    READ_BANK_ID(bankId, bankNibble);

    switch (bankId) {
    case BANK_CONST:
        GET_PARAM_16(value, param);
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G cons=", value, 4);
        }
        return value;
    case BANK1_8: {
        s32 offset = GET_PARAM_U8(param);
        value = Savemap.memory_bank_1[offset];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK1_16: {
        s32 offset = GET_PARAM_U8(param);
        value = Savemap.memory_bank_1[offset];
        value |= Savemap.memory_bank_1[offset + 1] << 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK2_8: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(2);
        value = Savemap.memory_bank_1[offset];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK2_16: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(2);
        value = Savemap.memory_bank_1[offset];
        value |= Savemap.memory_bank_1[offset + 1] << 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK3_8: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(3);
        value = Savemap.memory_bank_1[offset];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK3_16: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(3);
        value = Savemap.memory_bank_1[offset];
        value |= Savemap.memory_bank_1[offset + 1] << 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK4_8: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(4);
        value = Savemap.memory_bank_1[offset];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK4_16: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(4);
        value = Savemap.memory_bank_1[offset];
        value |= Savemap.memory_bank_1[offset + 1] << 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK5_8: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(5);
        value = Savemap.memory_bank_1[offset];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK5_16: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(5);
        value = Savemap.memory_bank_1[offset];
        value |= Savemap.memory_bank_1[offset + 1] << 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK_MAP_8: {
        s32 offset = GET_PARAM_U8(param);
        value = g_FieldMapVars[offset];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G mapv=", value, 4);
        }
        return value;
    }
    case BANK_MAP_16: {
        s32 offset = GET_PARAM_U8(param);
        value = g_FieldMapVars[offset];
        value |= g_FieldMapVars[offset + 1] << 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", offset, 4);
            FieldDebugPrintValue("G mapv=", value, 4);
        }
        return value;
    }
    }
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("G data err=", bankId, 2);
    }
    FieldEventDebugError("Bad Event arg!");
    return 0;
}

static void FieldEventWriteMemoryS16(s16 bankNibble, s16 param, s16 value) {
    u8 bankId;

    READ_BANK_ID(bankId, bankNibble);

    switch (bankId) {
    case BANK1_8: {
        s32 offset = GET_PARAM_U8(param);
        Savemap.memory_bank_1[offset] = value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK1_16: {
        s32 offset = GET_PARAM_U8(param);
        Savemap.memory_bank_1[offset] = value;
        Savemap.memory_bank_1[offset + 1] = value >> 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 4);
        }
        return;
    }
    case BANK2_8: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(2);
        Savemap.memory_bank_1[offset] = value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK2_16: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(2);
        Savemap.memory_bank_1[offset] = value;
        Savemap.memory_bank_1[offset + 1] = value >> 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 4);
        }
        return;
    }
    case BANK3_8: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(3);
        Savemap.memory_bank_1[offset] = value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK3_16: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(3);
        Savemap.memory_bank_1[offset] = value;
        Savemap.memory_bank_1[offset + 1] = value >> 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 4);
        }
        return;
    }
    case BANK4_8: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(4);
        Savemap.memory_bank_1[offset] = value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK4_16: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(4);
        Savemap.memory_bank_1[offset] = value;
        Savemap.memory_bank_1[offset + 1] = value >> 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 4);
        }
        return;
    }
    case BANK5_8: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(5);
        Savemap.memory_bank_1[offset] = value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK5_16: {
        s32 offset = GET_PARAM_U8(param) | SAVE_BANK_OFFSET(5);
        Savemap.memory_bank_1[offset] = value;
        Savemap.memory_bank_1[offset + 1] = value >> 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S glov=", value, 4);
        }
        return;
    }
    case BANK_MAP_8: {
        s32 offset = GET_PARAM_U8(param);
        g_FieldMapVars[offset] = value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S mapv=", value, 2);
        }
        return;
    }
    case BANK_MAP_16: {
        s32 offset = GET_PARAM_U8(param);
        g_FieldMapVars[offset] = value;
        g_FieldMapVars[offset + 1] = value >> 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", offset, 4);
            FieldDebugPrintValue("S mapv=", value, 4);
        }
        return;
    }
    }
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("S data err=", bankId, 2);
    }
    FieldEventDebugError("Bad Event arg!");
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
        FieldEventDebugError("Bad Event code!");
    }
    return 1;
}

// 0x5F  WAIT1 advances immediately and yields once.
s32 OpcodeFuncWait1(void) {
    PC_INC(1);
    return 1;
}

// 0x24  WAIT counts down on subsequent frames. A zero delay still yields once.
s32 OpcodeFuncWait(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wait", 2);
    }

    if (g_FieldWaitCounter[g_CurrentEntity] == 0) {
        GET_PARAM_16(g_FieldWaitCounter[g_CurrentEntity], 1);
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("wait_st=", g_FieldWaitCounter[g_CurrentEntity], 4);
        }
        if (g_FieldWaitCounter[g_CurrentEntity] == 0) {
            PC_INC(3);
            return 1;
        }
        return 1;
    }

    if (g_FieldWaitCounter[g_CurrentEntity] == 1) {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("wait_end=", 1, 4);
        }
        g_FieldWaitCounter[g_CurrentEntity] = 0;
        PC_INC(3);
        return 0;
    }

    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("wait=", g_FieldWaitCounter[g_CurrentEntity], 4);
    }

    g_FieldWaitCounter[g_CurrentEntity]--;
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

s32 OpcodeFuncLbyte(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("lbyte", 3);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryU8(2, 3));
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncHbyte(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("hbyte", 4);
    }
    FieldEventWriteMemoryU8(1, 2, FieldEventReadMemoryS16(2, 3) >> 8);
    PC_INC(5);
    return 0;
}

s32 OpcodeFunc2byte(void) {
    s16 lhs;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("2byte", 5);
    }
    lhs = FieldEventReadMemoryU8(2, 4);
    FieldEventWriteMemoryS16(1, 3, lhs | (FieldEventReadMemoryU8(4, 5) << 8));
    PC_INC(6);
    return 0;
}

// Indexed bank access

// 0x9D SETX and 0x9E GETX fall through one case per bank to build a linear address.
// Original bug: both read the offset at byte 3 and the final operand at byte 5, one byte early.
// The base address doubles as the low byte of the offset and byte 6 goes unused.
s32 OpcodeFuncSetx(void) {
    s16 offset;
    u8 bank;
    u8 value;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("setx", 6);
    }
    bank = GET_PARAM_U8(1) >> 4;
    offset = GET_PARAM_U8(3) + FieldEventReadMemoryS16(2, 3);
    value = FieldEventReadMemoryU8(4, 5);
    switch (bank) {
    case BANK5_8:
        offset += SAVE_BANK_SIZE;
    case BANK4_8:
        offset += SAVE_BANK_SIZE;
    case BANK3_8:
        offset += SAVE_BANK_SIZE;
    case BANK2_8:
        offset += SAVE_BANK_SIZE;
    case BANK1_8:
        if (offset >= SAVE_BANKS_SIZE) {
            offset = SAVE_BANKS_SIZE - 1;
        }
        Savemap.memory_bank_1[offset] = value;
        break;
    case BANK_MAP_8:
        if (offset >= LEN(g_FieldMapVars)) {
            offset = LEN(g_FieldMapVars) - 1;
        }
        g_FieldMapVars[offset] = value;
        break;
    }
    PC_INC(7);
    return 0;
}

s32 OpcodeFuncGetx(void) {
    s16 offset;
    u8 bank;
    u8 value;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("getx", 6);
    }
    bank = GET_PARAM_U8(1) >> 4;
    offset = GET_PARAM_U8(3) + FieldEventReadMemoryS16(2, 3);
    // Any other bank leaves the value unset
    switch (bank) {
    case BANK5_8:
        offset += SAVE_BANK_SIZE;
    case BANK4_8:
        offset += SAVE_BANK_SIZE;
    case BANK3_8:
        offset += SAVE_BANK_SIZE;
    case BANK2_8:
        offset += SAVE_BANK_SIZE;
    case BANK1_8:
        if (offset >= SAVE_BANKS_SIZE) {
            offset = SAVE_BANKS_SIZE - 1;
        }
        value = Savemap.memory_bank_1[offset];
        break;
    case BANK_MAP_8:
        if (offset >= LEN(g_FieldMapVars)) {
            offset = LEN(g_FieldMapVars) - 1;
        }
        value = g_FieldMapVars[offset];
        break;
    }

    FieldEventWriteMemoryU8(4, 5, value);
    PC_INC(7);
    return 0;
}

// 0x9F SRCHX searches an inclusive range. It returns -1 or an index from the start of
// the entire save area for script variables (or from the map bank for BANK_MAP_8).
s32 OpcodeFuncSrchx(void) {
    s16 end;
    s16 start;
    u8 bank;
    u8 value;
    s16 i;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("srchx", 8);
    }
    bank = GET_PARAM_U8(1) >> 4;
    start = GET_PARAM_U8(4) + FieldEventReadMemoryS16(2, 5);
    end = GET_PARAM_U8(4) + FieldEventReadMemoryS16(3, 7);
    value = FieldEventReadMemoryU8(4, 9);
    switch (bank) {
    case BANK5_8:
        start += SAVE_BANK_SIZE;
        end += SAVE_BANK_SIZE;
    case BANK4_8:
        start += SAVE_BANK_SIZE;
        end += SAVE_BANK_SIZE;
    case BANK3_8:
        start += SAVE_BANK_SIZE;
        end += SAVE_BANK_SIZE;
    case BANK2_8:
        start += SAVE_BANK_SIZE;
        end += SAVE_BANK_SIZE;
    case BANK1_8:
        if (start >= SAVE_BANKS_SIZE) {
            start = SAVE_BANKS_SIZE - 1;
        }
        if (end >= SAVE_BANKS_SIZE) {
            end = SAVE_BANKS_SIZE - 1;
        }
        for (i = start; i <= end; i++) {
            if (Savemap.memory_bank_1[i] == value) {
                FieldEventWriteMemoryS16(6, 10, i);
                PC_INC(11);
                return 0;
            }
        }
        break;
    case BANK_MAP_8:
        if (start >= LEN(g_FieldMapVars)) {
            start = LEN(g_FieldMapVars) - 1;
        }
        if (end >= LEN(g_FieldMapVars)) {
            end = LEN(g_FieldMapVars) - 1;
        }
        for (i = start; i <= end; i++) {
            if (g_FieldMapVars[i] == value) {
                FieldEventWriteMemoryS16(6, 10, i);
                PC_INC(11);
                return 0;
            }
        }
        break;
    }
    FieldEventWriteMemoryS16(6, 10, -1);
    PC_INC(11);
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

// Line triggers and collision

s32 OpcodeFuncLine(void) {
    s16 value;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("line", 8);
    }

    if (g_FieldLineCount >= LEN(g_FieldLines)) {
        FieldEventDebugError("many lineobj!");
        PC_INC(13);
        return 0;
    }

    g_EntityToLine[g_CurrentEntity] = g_FieldLineCount;
    GET_PARAM_16(value, 1);
    g_FieldLines[g_FieldLineCount].pos.x1 = value;
    GET_PARAM_16(value, 3);
    g_FieldLines[g_FieldLineCount].pos.y1 = value;
    GET_PARAM_16(value, 5);
    g_FieldLines[g_FieldLineCount].pos.z1 = value;
    GET_PARAM_16(value, 7);
    g_FieldLines[g_FieldLineCount].pos.x2 = value;
    GET_PARAM_16(value, 9);
    g_FieldLines[g_FieldLineCount].pos.y2 = value;
    GET_PARAM_16(value, 11);
    g_FieldLines[g_FieldLineCount].pos.z2 = value;
    g_FieldLines[g_FieldLineCount].isActive = 1;
    g_FieldLines[g_FieldLineCount].entityId = g_CurrentEntity;
    g_FieldLineCount++;
    PC_INC(13);
    return 0;
}

s32 OpcodeFuncSline(void) {
    u8 lineId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("sline", 8);
    }
    lineId = g_EntityToLine[g_CurrentEntity];
    g_FieldLines[lineId].pos.x1 = FieldEventReadMemoryS16(1, 4);
    g_FieldLines[lineId].pos.y1 = FieldEventReadMemoryS16(2, 6);
    g_FieldLines[lineId].pos.z1 = FieldEventReadMemoryS16(3, 8);
    g_FieldLines[lineId].pos.x2 = FieldEventReadMemoryS16(4, 10);
    g_FieldLines[lineId].pos.y2 = FieldEventReadMemoryS16(5, 12);
    g_FieldLines[lineId].pos.z2 = FieldEventReadMemoryS16(6, 14);
    PC_INC(16);
    return 0;
}

s32 OpcodeFuncLinon(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("linon", 1);
    }
    g_FieldLines[g_EntityToLine[g_CurrentEntity]].isActive = GET_PARAM_U8(1);
    if (GET_PARAM_U8(1) == 0) {
        g_FieldLines[g_EntityToLine[g_CurrentEntity]].touch = 0;
    }
    PC_INC(2);
    return 0;
}

// 0x2B  SLIP allows the player to slide along the wall defined by LINE when the operand is zero.
s32 OpcodeFuncSlip(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("slip", 1);
    }
    g_FieldLines[g_EntityToLine[g_CurrentEntity]].slipDisabled = GET_PARAM_U8(1);
    PC_INC(2);
    return 0;
}

// Conditional branches

// On failure, count from the displacement itself (byte 5 or 7). Short displacements are unsigned.
// 0x14  IF compares two unsigned bytes.
s32 OpcodeFuncIf(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("if", 5);
    }
    if (IfCheck()) {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("if=true", 0, 0);
        }
        PC_INC(6);
    } else {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("if=false", 0, 0);
        }
        PC_INC(GET_PARAM_U8(5) + 5);
    }
    return 0;
}

// 0x15  LIF compares two unsigned bytes with a signed 16-bit branch displacement.
s32 OpcodeFuncLif(void) {
    s16 param;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("lif", 6);
    }
    if (IfCheck()) {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("lif=true", 0, 0);
        }
        PC_INC(7);
    } else {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("lif=false", 0, 0);
        }
        GET_PARAM_16(param, 5);
        PC_INC(param + 5);
    }
    return 0;
}

// The comparison of all IF opcodes. IF2U compares as u16, but its bits are taken as in IF2. An unknown operator leaves
// the result unset.
#define CHECK_CONDITION(result, ope, a, b, cast)                                                                       \
    switch (ope) {                                                                                                     \
    case IF_EQ:                                                                                                        \
        result = (cast)(a) == (cast)(b);                                                                               \
        break;                                                                                                         \
    case IF_NOT_EQ:                                                                                                    \
        result = (cast)(a) != (cast)(b);                                                                               \
        break;                                                                                                         \
    case IF_GT:                                                                                                        \
        result = (cast)(a) > (cast)(b);                                                                                \
        break;                                                                                                         \
    case IF_LT:                                                                                                        \
        result = (cast)(a) < (cast)(b);                                                                                \
        break;                                                                                                         \
    case IF_GTE:                                                                                                       \
        result = (cast)(a) >= (cast)(b);                                                                               \
        break;                                                                                                         \
    case IF_LTE:                                                                                                       \
        result = (cast)(a) <= (cast)(b);                                                                               \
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
        if (g_DebugLevel & DEBUG_ANY) {                                                                                \
            FieldDebugPrintValue("ope err=", ope, 2);                                                                  \
        }                                                                                                              \
        break;                                                                                                         \
    }

static u32 IfCheck(void) {
    u8 ope;
    u8 result;

    ope = GET_PARAM_U8(4);
    CHECK_CONDITION(result, ope, FieldEventReadMemoryU8(1, 2), FieldEventReadMemoryU8(2, 3), u8);
    return result;
}

// 0x16  IF2 compares signed 16-bit operands.
s32 OpcodeFuncIf2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("if2", 7);
    }
    if (If2CheckSigned() != 0) {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("if2=true", 0, 0);
        }
        PC_INC(8);
    } else {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("if2=false", 0, 0);
        }
        PC_INC(GET_PARAM_U8(7) + 7);
    }
    return 0;
}

// 0x17  LIF2 compares signed 16-bit operands with a signed 16-bit displacement.
s32 OpcodeFuncLif2(void) {
    s16 param;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("lif2", 8);
    }
    if (If2CheckSigned() != 0) {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("lif2=true", 0, 0);
        }
        PC_INC(9);
    } else {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("lif2=false", 0, 0);
        }
        GET_PARAM_16(param, 7);
        PC_INC(param + 7);
    }
    return 0;
}

// Original bug: both IF2 variants truncate bitwise results to u8, losing bits 8 through 15.
static u32 If2CheckSigned(void) {
    u8 ope;
    u8 result;

    ope = GET_PARAM_U8(6);
    CHECK_CONDITION(result, ope, FieldEventReadMemoryS16(1, 2), FieldEventReadMemoryS16(2, 4), s16);
    return result;
}

// 0x18  IF2U compares unsigned 16-bit operands.
s32 OpcodeFuncIf2u(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("if2", 7);
    }
    if (If2CheckUnsigned()) {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("if2=true", 0, 0);
        }
        PC_INC(8);
    } else {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("if2=false", 0, 0);
        }
        PC_INC(GET_PARAM_U8(7) + 7);
    }
    return 0;
}

// 0x19  LIF2U compares unsigned 16-bit operands with a signed 16-bit displacement.
s32 OpcodeFuncLif2u(void) {
    s16 param;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("lif2", 8);
    }
    if (If2CheckUnsigned() != 0) {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("lif2=true", 0, 0);
        }
        PC_INC(9);
    } else {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("lif2=false", 0, 0);
        }
        GET_PARAM_16(param, 7);
        PC_INC(param + 7);
    }
    return 0;
}

static u32 If2CheckUnsigned(void) {
    u8 ope;
    u8 result;

    ope = GET_PARAM_U8(6);
    CHECK_CONDITION(result, ope, FieldEventReadMemoryS16(1, 2), FieldEventReadMemoryS16(2, 4), u16);
    return result;
}

// Controller input

// 0x30  KEY! tests the buttons held on controller 1. None of the selected buttons means branch.
s32 OpcodeFuncKeyEx(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("key!", 3);
    }
    if (GET_PARAM_U8(2) & KEY_MAPPED) {
        return KeyCheck(g_FieldStatePtr->activeKeys);
    }
    return KeyCheck(g_FieldStatePtr->activeKeysRaw);
}

// 0x31  KEYON tests buttons pressed this frame.
s32 OpcodeFuncKeyon(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("keyon", 3);
    }
    if (GET_PARAM_U8(2) & KEY_MAPPED) {
        return KeyCheck(g_FieldStatePtr->pressedKeys);
    }
    return KeyCheck(g_FieldStatePtr->pressedKeysRaw);
}

// 0x32  KEYOF tests buttons released this frame.
s32 OpcodeFuncKeyof(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("keyof", 3);
    }
    if (GET_PARAM_U8(2) & KEY_MAPPED) {
        return KeyCheck(g_FieldStatePtr->releasedKeys);
    }
    return KeyCheck(g_FieldStatePtr->releasedKeysRaw);
}

static s32 KeyCheck(u16 keys) {
    u16 param;

    GET_PARAM_16(param, 1);
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("key now=", keys, 4);
        FieldDebugPrintValue("key chk=", param, 4);
    }
    if (keys & param) {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("key=true", 0, 0);
        }
        PC_INC(4);
    } else {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("key=false", 0, 0);
        }
        PC_INC(GET_PARAM_U8(3) + 3);
    }
    return 0;
}

// Script requests and returns

// 0x01 to 0x03 select an entity, 0x04 to 0x06 a party member. Byte 2 packs priority and script ID.
s32 OpcodeFuncReq(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("req", 2);
    }
    return FieldEventRequest(REQUEST_NO_WAIT, GET_PARAM_U8(1), GET_PRIORITY(GET_PARAM_U8(2)),
                             GET_SCRIPTID(GET_PARAM_U8(2)));
}

s32 OpcodeFuncReqsw(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("reqsw", 2);
    }
    return FieldEventRequest(REQUEST_WAIT_START, GET_PARAM_U8(1), GET_PRIORITY(GET_PARAM_U8(2)),
                             GET_SCRIPTID(GET_PARAM_U8(2)));
}

s32 OpcodeFuncReqew(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("reqew", 2);
    }
    return FieldEventRequest(REQUEST_WAIT_END, GET_PARAM_U8(1), GET_PRIORITY(GET_PARAM_U8(2)),
                             GET_SCRIPTID(GET_PARAM_U8(2)));
}

s32 OpcodeFuncPreq(void) {
    u8 charId;
    u8 entityId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("preq", 2);
    }
    charId = FIELD_PARTY(GET_PARAM_U8(1));
    GET_CHAR_ENTITY(entityId, charId);
    return FieldEventRequest(REQUEST_NO_WAIT, entityId, GET_PRIORITY(GET_PARAM_U8(2)), GET_SCRIPTID(GET_PARAM_U8(2)));
}

s32 OpcodeFuncPrqsw(void) {
    u8 charId;
    u8 entityId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("prqsw", 2);
    }
    charId = FIELD_PARTY(GET_PARAM_U8(1));
    GET_CHAR_ENTITY(entityId, charId);
    return FieldEventRequest(REQUEST_WAIT_START, entityId, GET_PRIORITY(GET_PARAM_U8(2)),
                             GET_SCRIPTID(GET_PARAM_U8(2)));
}

s32 OpcodeFuncPrqew(void) {
    u8 charId;
    u8 entityId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("prqew", 2);
    }
    charId = FIELD_PARTY(GET_PARAM_U8(1));
    GET_CHAR_ENTITY(entityId, charId);
    return FieldEventRequest(REQUEST_WAIT_END, entityId, GET_PRIORITY(GET_PARAM_U8(2)), GET_SCRIPTID(GET_PARAM_U8(2)));
}

static s32 FieldEventRequest(s16 type, u8 target, u8 priority, u8 scriptId) {
    s32 scriptOffset;
    s32 entityDataSize;
    s32 extrasHeaderSize;

    if (target == NO_ENTITY) {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("rqew=no one", 0, 0);
        }
        PC_INC(3);
        return 0;
    }

    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugStringCopy(g_DebugMessageBuffer, "rq=");
        FieldDebugStringConcat(g_DebugMessageBuffer, GET_ENTITY_NAME(target));
        FieldDebugStringConcat(g_DebugMessageBuffer, "/");
        FieldDebugPrintValue(g_DebugMessageBuffer, scriptId, 2);
    }

    switch (type) {
    case REQUEST_NO_WAIT:
    case REQUEST_WAIT_START:
        break;
    case REQUEST_WAIT_END:
        if (g_FieldScriptSyncWaitEntity[target][priority] == g_CurrentEntity) {
            switch (g_FieldScriptSyncState[target][priority]) {
            case SYNC_WAITING:
                if (g_DebugLevel & DEBUG_ANY) {
                    FieldDebugPrintValue("rqew=wait", 0, 0);
                }
                return 1;
            case SYNC_DONE:
                if (g_DebugLevel & DEBUG_ANY) {
                    FieldDebugPrintValue("rqew=end", 0, 0);
                }
                g_FieldScriptSyncState[target][priority] = SYNC_NONE;
                g_FieldScriptSyncWaitEntity[target][priority] = NO_ENTITY;
                PC_INC(3);
                return 0;
            }
        }
        break;
    }

    if (g_FieldScriptPriority[target] == priority) {
        switch (type) {
        case REQUEST_NO_WAIT:
            PC_INC(3);
            if (g_DebugLevel & DEBUG_ANY) {
                FieldDebugPrintValue("rq=skip", 0, 0);
            }
            return 0;
        case REQUEST_WAIT_START:
        case REQUEST_WAIT_END:
            if (g_DebugLevel & DEBUG_ANY) {
                FieldDebugPrintValue("rqw=busy", 0, 0);
            }
            return 1;
        }
        return 1;
    }
    if (g_FieldScriptPriority[target] < priority) {
        if (g_SavedFieldScriptPC[target][priority] != 0) {
            switch (type) {
            case REQUEST_NO_WAIT:
                PC_INC(3);
                if (g_DebugLevel & DEBUG_ANY) {
                    FieldDebugPrintValue("rq=skip", 0, 0);
                }
                return 0;
            case REQUEST_WAIT_START:
            case REQUEST_WAIT_END:
                if (g_DebugLevel & DEBUG_ANY) {
                    FieldDebugPrintValue("rqw=busy", 0, 0);
                }
                return 1;
            }
            return 1;
        }
        scriptOffset = scriptId * 2;
        entityDataSize = target * ENTITY_SCRIPTS_SIZE;
        extrasHeaderSize = (s16)(g_FieldScripts->numExtras * 4);

        // The names of the entities take 8 bytes each. As a product, here and below, the additions come in another
        // order.
        GET_FIELD_SCRIPT_OFFSET(g_SavedFieldScriptPC[target][priority], scriptOffset,
                                entityDataSize + (g_FieldScripts->numEntities << 3), extrasHeaderSize);

        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("rq=send", 0, 0);
        }

        switch (type) {
        case REQUEST_NO_WAIT:
        case REQUEST_WAIT_START:
            PC_INC(3);
            return 0;
        case REQUEST_WAIT_END:
            g_FieldScriptSyncWaitEntity[target][priority] = g_CurrentEntity;
            g_FieldScriptSyncState[target][priority] = SYNC_WAITING;
            return 1;
        }
        return 1;
    }
    if (g_FieldScriptSyncState[target][priority] == SYNC_NONE) {
        s32 scriptOffset;
        s32 entityDataSize;
        s32 extrasHeaderSize;

        g_FieldSavedScriptIds[target][priority] = scriptId;
        g_SavedFieldScriptPC[target][g_FieldScriptPriority[target]] = g_FieldScriptPC[target];

        extrasHeaderSize = (s16)(g_FieldScripts->numExtras * 4);
        scriptOffset = scriptId * 2;
        entityDataSize = target * ENTITY_SCRIPTS_SIZE;

        GET_FIELD_SCRIPT_OFFSET(g_FieldScriptPC[target], scriptOffset,
                                entityDataSize + (g_FieldScripts->numEntities << 3), extrasHeaderSize);

        g_FieldScriptPriority[target] = priority;

        if (g_EntityToModel[target] != NO_MODEL) {
            ENTITY_MODEL(target).scriptedMoveMode = SMODE_NONE;
        }
        g_FieldWaitCounter[target] = 0;

        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("rq=send", 0, 0);
        }

        switch (type) {
        case REQUEST_NO_WAIT:
        case REQUEST_WAIT_START:
            PC_INC(3);
            return 0;
        case REQUEST_WAIT_END:
            g_FieldScriptSyncWaitEntity[target][priority] = g_CurrentEntity;
            g_FieldScriptSyncState[target][priority] = SYNC_WAITING;
            return 1;
        }
        return 1;
    }
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("rqw=busy*", 0, 0);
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

        // The addresses spelled out: as indexes the operands of the two additions change places
        activePcSlot = (u16*)((entity * sizeof(*fieldScriptPC)) + (u_long)fieldScriptPC);
        loopSavedRow = (u16*)((entity * sizeof(*savedPC)) + (u_long)savedPC);
        nextPc = loopSavedRow[g_FieldScriptPriority[entity]];

        *activePcSlot = nextPc;
        scriptPc = nextPc;
    }

    g_SavedFieldScriptPC[g_CurrentEntity][g_FieldScriptPriority[g_CurrentEntity]] = 0;
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("ret=", g_FieldScriptPriority[g_CurrentEntity], 2);
    }
    return 0;
}

// Ends the running scripts up to a priority and starts another script there. Bug: the loop stops one priority early, so
// an entity that waits with REQEW for the script at priority - 1 is not released.
s32 OpcodeFuncRetto(void) {
    s16 scriptId;
    u8 priority;
    s32 extrasHeaderSize;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("retto", 1);
    }

    priority = GET_PRIORITY(GET_PARAM_U8(1));
    scriptId = GET_SCRIPTID(GET_PARAM_U8(1));

    while (g_FieldScriptPriority[g_CurrentEntity] < (priority - 1) &&
           g_FieldScriptPriority[g_CurrentEntity] < LOWEST_PRIORITY) {
        if (g_FieldScriptSyncState[g_CurrentEntity][g_FieldScriptPriority[g_CurrentEntity]] == SYNC_WAITING) {
            g_FieldScriptSyncState[g_CurrentEntity][g_FieldScriptPriority[g_CurrentEntity]] = SYNC_DONE;
        }
        g_FieldScriptPriority[g_CurrentEntity]++;
        g_SavedFieldScriptPC[g_CurrentEntity][g_FieldScriptPriority[g_CurrentEntity]] = 0;
    }
    g_FieldSavedScriptIds[g_CurrentEntity][priority] = scriptId;
    extrasHeaderSize = (s16)(g_FieldScripts->numExtras * 4);

    GET_FIELD_SCRIPT_OFFSET(g_FieldScriptPC[g_CurrentEntity], scriptId * 2,
                            (g_FieldScripts->numEntities * ENTITY_NAME_SIZE) + (g_CurrentEntity * ENTITY_SCRIPTS_SIZE),
                            extrasHeaderSize);

    g_FieldScriptPriority[g_CurrentEntity] = priority;
    if (g_DebugLevel & DEBUG_ANY) {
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
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("evt cmd=", g_FieldStatePtr->eventCmd, 2);
    }
    return 1;
}

s32 OpcodeFuncPmjmp(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("pmjmp", 8);
    }
    GET_PARAM_16(g_FieldPreloadMapId, 1);
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncPmjmp2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("pmjmp", 8);
    }
    if (g_FieldPreloadState == PRELOAD_DONE) {
        PC_INC(1);
        return 0;
    }
    return 1;
}

s32 OpcodeFuncMgame(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mgame", 8);
    }

    switch (g_FieldStatePtr->eventCmd) {
    case EVTCMD_NONE:
        g_FieldStatePtr->eventCmd = EVTCMD_LOAD_MINIGAME;
        g_FieldStatePtr->eventCmdState = EVTCMDST_IDLE;
        // Set field map and PC position the minigame will exit to once it's done
        GET_PARAM_16(g_FieldStatePtr->eventCmdParam, 1);
        GET_PARAM_16(g_FieldStatePtr->pcPosX, 3);
        GET_PARAM_16(g_FieldStatePtr->pcPosY, 5);
        GET_PARAM_16(g_FieldStatePtr->pcPosI, 7);
        g_FieldStatePtr->pcDirection = GET_PARAM_U8(9);
        FIELD_MINIGAME(*g_FieldStatePtr) = GET_PARAM_U8(10);
        return 1;
    case EVTCMD_LOAD_MINIGAME:
        if (g_FieldStatePtr->eventCmdState == EVTCMDST_DONE) {
            PC_INC(11);
            g_FieldStatePtr->eventCmd = EVTCMD_NONE;
            return 0;
        }
        break;
    }
    return 1;
}

s32 OpcodeFuncBatle(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("batle", 3);
    }

    switch (g_FieldStatePtr->eventCmd) {
    case EVTCMD_NONE:
        DialogResetTextAll();
        g_FieldStatePtr->eventCmd = EVTCMD_ENTERING_BATTLE;
        g_FieldStatePtr->eventCmdParam = FieldEventReadMemoryS16(2, 2);
        g_FieldStatePtr->eventCmdState = EVTCMDST_IDLE;
        g_FieldEventReinit = 1;
        return 1;
    case EVTCMD_ENTERING_BATTLE:
        if (g_FieldStatePtr->eventCmdState == EVTCMDST_DONE) {
            PC_INC(4);
            g_FieldStatePtr->eventCmd = EVTCMD_NONE;
            g_FieldStatePtr->eventCmdState = EVTCMDST_IDLE;
            return 0;
        }
        break;
    }
    return 1;
}

// Music and sound commands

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
// AKAO2 widens the first argument to 16 bits, moving all later arguments by one byte.
s32 OpcodeFuncAkao(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("akao", 3);
    }
    FieldEventClearAkaoStruct();
    g_AkaoCmd.opcode = GET_PARAM_U8(4);
    g_AkaoCmd.params[0] = FieldEventReadMemoryU8(1, 5);
    g_AkaoCmd.params[1] = FieldEventReadMemoryS16(2, 6);
    g_AkaoCmd.params[2] = FieldEventReadMemoryS16(3, 8);
    g_AkaoCmd.params[3] = FieldEventReadMemoryS16(4, 10);
    g_AkaoCmd.params[4] = FieldEventReadMemoryS16(6, 12);
    AkaoExec();
    PC_INC(14);
    return 0;
}

s32 OpcodeFuncAkao2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("akao2", 3);
    }
    FieldEventClearAkaoStruct();
    g_AkaoCmd.opcode = GET_PARAM_U8(4);
    g_AkaoCmd.params[0] = FieldEventReadMemoryS16(1, 5);
    g_AkaoCmd.params[1] = FieldEventReadMemoryS16(2, 7);
    g_AkaoCmd.params[2] = FieldEventReadMemoryS16(3, 9);
    g_AkaoCmd.params[3] = FieldEventReadMemoryS16(4, 11);
    g_AkaoCmd.params[4] = FieldEventReadMemoryS16(6, 13);
    AkaoExec();
    PC_INC(15);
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

s32 OpcodeFuncCmusc(void) {
    u32 result;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("cmusc", 5);
    }
    FieldEventClearAkaoStruct();
    g_AkaoCmd.opcode = GET_PARAM_U8(3);
    g_AkaoCmd.params[1] = FieldEventReadMemoryS16(3, 4);
    g_AkaoCmd.params[2] = FieldEventReadMemoryS16(4, 6);
    result = SetAndApplyAkao();
    PC_INC(6);
    return result;
}

static s32 SetAndApplyAkao(void) {
    // Index of the song among the extra blocks of the script file, which are the songs and tutorials of the map.
    u8 akaoId;

    if (g_FieldMusicLock == 0) {
        akaoId = GET_PARAM_U8(1);
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("music=", akaoId, 2);
        }
        g_AkaoCmd.params[0] = (u_long)(FIELD_SCRIPT_BYTES + GetExtraBlockOffset(akaoId));
        g_FieldStatePtr->nextFieldMusic = (u8*)g_AkaoCmd.params[0];
        AkaoExec();
    }
    PC_INC(2);
    return 0;
}

static u32 GetExtraBlockOffset(s16 extraId) {
    u8* entry;
    u32 offset;

    entry = extraId * 4 + g_FieldScripts->numEntities * ENTITY_NAME_SIZE + FIELD_SCRIPT_BYTES;
    offset = entry[sizeof(FieldScriptHeader)];
    offset |= entry[sizeof(FieldScriptHeader) + 1] << 8;
    offset |= entry[sizeof(FieldScriptHeader) + 2] << 16;
    offset |= entry[sizeof(FieldScriptHeader) + 3] << 24;
    return offset;
}

s32 OpcodeFuncBmusc(void) {
    u8 akaoId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("bmusc", 1);
    }
    if (g_FieldMusicLock == 0) {
        akaoId = GET_PARAM_U8(1);
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("bmusic=", akaoId, 2);
        }
        g_FieldStatePtr->nextBattleMusic = FIELD_SCRIPT_BYTES + GetExtraBlockOffset(akaoId);
    } else {
        g_FieldStatePtr->nextBattleMusic = NULL;
    }
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncFmusc(void) {
    u8 akaoId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("fmusc", 1);
    }
    if (g_FieldMusicLock == 0) {
        akaoId = GET_PARAM_U8(1);
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("bmusic=", akaoId, 2); // bug: the text is that of BMUSC
        }
        g_FieldStatePtr->nextFieldMusic = FIELD_SCRIPT_BYTES + GetExtraBlockOffset(akaoId);
    } else {
        g_FieldStatePtr->nextFieldMusic = NULL;
    }
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncTutor(void) {
    u8 tutorialId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("tutor", 1);
    }

    if (g_FieldStatePtr->eventCmd == EVTCMD_NONE) {
        g_FieldStatePtr->eventCmd = EVTCMD_PARTY_MENU;
        g_FieldStatePtr->eventCmdParam = 1; // Tells party menu module to start tutorial.
        g_FieldStatePtr->eventCmdState = EVTCMDST_IDLE;
        g_FieldEventReinit = 1;
        tutorialId = GET_PARAM_U8(1);
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("data=", tutorialId, 2);
        }
        g_MenuTutorial = (GetExtraBlockOffset(tutorialId) + FIELD_SCRIPT_BYTES);
        return 1;
    }

    if (g_FieldStatePtr->eventCmd == EVTCMD_PARTY_MENU) {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("evt result=", g_FieldStatePtr->eventCmdState, 2);
        }
        if (g_FieldStatePtr->eventCmdState == EVTCMDST_DONE) {
            g_FieldStatePtr->eventCmd = EVTCMD_NONE;
            g_FieldStatePtr->eventCmdState = EVTCMDST_IDLE;
            PC_INC(2);
            return 0;
        }
    }
    return 1;
}

// 0xF5  MULCK blocks MUSIC, MUSVT, MUSVM and CMUSC. BMUSC and FMUSC clear the next song while locked.
s32 OpcodeFuncMulck(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mulck", 1);
    }
    g_FieldMusicLock = GET_PARAM_U8(1);
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncBgmovie(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("bgmovie", 1);
    }
    g_FieldStatePtr->backgroundMovieEnabled = GET_PARAM_U8(1);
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

// 0x0E  DSKCG requests the disc-change screen if needed and waits for EVTCMDST_DONE.
s32 OpcodeFuncDskcg(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("dskcg", 1);
    }
    switch (g_FieldStatePtr->eventCmd) {
    case EVTCMD_NONE:
        g_FieldStatePtr->eventCmd = EVTCMD_CD_CHANGE;
        Savemap.memory_bank_4[BANK4_DISC_NUMBER] = GET_PARAM_U8(1);
        return 1;
    case EVTCMD_CD_CHANGE:
        if (g_FieldStatePtr->eventCmdState == EVTCMDST_DONE) {
            g_FieldStatePtr->eventCmd = EVTCMD_NONE;
            PC_INC(2);
            return 0;
        }
        return 1;
    default:
        return 1;
    }
}

// Player control and field state

// 0x33  UC locks player control with 1 and releases it with 0. Release restores the default animation.
s32 OpcodeFuncUc(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("uc", 1);
    }
    g_CharacterLock = g_FieldStatePtr->characterLock = GET_PARAM_U8(1);
    if (g_CharacterLock == 0) {
        g_FieldModelAnimStatus[g_FieldStatePtr->pcModelId] = ANIMSTATUS_DEFAULT_LOOP;
    }
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncBtlon(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("btlon", 1);
    }
    g_FieldStatePtr->battlesDisabled = GET_PARAM_U8(1);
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
    THIS_MODEL_ID = g_FieldModelCount++;
    THIS_MODEL.charId = GET_PARAM_U8(1);
    THIS_MODEL.visible = 1;
    THIS_MODEL.entityId = g_CurrentEntity;
    PC_INC(2);
    return 0;
}

// 0xA2  DFANM sets the default loop and releases a held frame. Operand 2 divides the base speed.
s32 OpcodeFuncDfanm(void) {
    u8 modelIdx;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("dfanm", 2);
    }
    if (THIS_MODEL_ID != NO_MODEL) {
        g_FieldModelAnimId[THIS_MODEL_ID] = GET_PARAM_U8(1);
        g_FieldModelDefaultAnimSpeed[THIS_MODEL_ID] = g_FieldModelBaseAnimSpeed[THIS_MODEL_ID] / GET_PARAM_U8(2);
        modelIdx = THIS_MODEL_ID;
        if (g_FieldModelAnimStatus[modelIdx] == ANIMSTATUS_HOLD_FRAME) {
            g_FieldModelAnimStatus[modelIdx] = ANIMSTATUS_DEFAULT_LOOP;
        }
    }
    PC_INC(3);
    return 1;
}

// 0xDC  CCANM selects the idle, walk or run animation. The second operand is ignored.
s32 OpcodeFuncCcanm(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("ccanm", 3);
    }
    switch (GET_PARAM_U8(3)) {
    case CCANM_IDLE:
        g_FieldStatePtr->idleAnimId = GET_PARAM_U8(1);
        break;
    case CCANM_WALK:
        g_FieldStatePtr->walkAnimId = GET_PARAM_U8(1);
        break;
    case CCANM_RUN:
        g_FieldStatePtr->runAnimId = GET_PARAM_U8(1);
        break;
    }
    PC_INC(4);
    return 0;
}

// Start at frame zero. Operand 1 selects the animation and operand 2 divides its base speed.
static void StartModelAnimation(void) {
    FieldModelAnimation* anims;
    FieldModel* model;

    THIS_MODEL.activeAnimId = GET_PARAM_U8(1);
    THIS_MODEL.animSpeed = g_FieldModelBaseAnimSpeed[THIS_MODEL_ID] / GET_PARAM_U8(2);
    THIS_MODEL.animCurrentFrame = 0;

    model = &g_FieldModelData->models[g_FieldModelLoaderData[THIS_MODEL_ID].modelEntryIndex];
    anims = GET_ANIMATIONS(model);
    THIS_MODEL.animLastFrame = anims[g_FieldEntity[THIS_MODEL_ID].activeAnimId].frameCount - 1;
}

// 0xA3/0xAE  ANIME1 waits for the end of playback. ANIME2 continues immediately. Both restore the default loop.
s32 OpcodeFuncAnime(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("anime", 2);
    }

    if (THIS_MODEL_ID == NO_MODEL) {
        PC_INC(3);
        return 0;
    }

    switch (g_FieldModelAnimStatus[THIS_MODEL_ID]) {
    case ANIMSTATUS_DEFAULT_LOOP:
    case ANIMSTATUS_SCRIPTED_LOOP:
    case ANIMSTATUS_HOLD_FRAME:
        StartModelAnimation();
        if (g_FieldCurrentOpcode == OPCODE_ANIME2) {
            g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_PLAY_ONCE_THEN_RESET;
            PC_INC(3);
            return 0;
        }
        g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_PLAY_ONCE_SYNC;
        break;
    case ANIMSTATUS_PLAY_ONCE_SYNC_DONE:
        g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_DEFAULT_LOOP;
        PC_INC(3);
        return 0;
    }
    return 1;
}

// 0xAF/0xBA  ANIM!1 continues immediately. ANIM!2 waits. Both hold the last frame.
s32 OpcodeFuncAnimEx(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("anim!", 2);
    }

    if (THIS_MODEL_ID == NO_MODEL) {
        PC_INC(3);
        return 0;
    }

    switch (g_FieldModelAnimStatus[THIS_MODEL_ID]) {
    case ANIMSTATUS_DEFAULT_LOOP:
    case ANIMSTATUS_SCRIPTED_LOOP:
    case ANIMSTATUS_HOLD_FRAME:
        StartModelAnimation();
        if (g_FieldCurrentOpcode == OPCODE_ANIM_EX1) {
            g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_PLAY_ONCE_THEN_HOLD;
            PC_INC(3);
            return 0;
        }
        g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_PLAY_ONCE_SYNC;
        break;
    case ANIMSTATUS_PLAY_ONCE_SYNC_DONE:
        g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_HOLD_FRAME;
        PC_INC(3);
        return 0;
    }
    return 1;
}

// 0xB0 CANIM1 continues immediately. 0xBB CANIM2 waits. Both divide the frame range by speed.
s32 OpcodeFuncCanim(void) {
    FieldModel* model;
    FieldModelAnimation* anims;
    s16 animationLastFrame;
    s16 requestedLastFrame;
    s16 speed;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("canim", 4);
    }

    if (THIS_MODEL_ID == NO_MODEL) {
        PC_INC(5);
        return 0;
    }

    switch (g_FieldModelAnimStatus[THIS_MODEL_ID]) {
    case ANIMSTATUS_DEFAULT_LOOP:
    case ANIMSTATUS_SCRIPTED_LOOP:
    case ANIMSTATUS_HOLD_FRAME: {
        speed = GET_PARAM_U8(4);
        THIS_MODEL.activeAnimId = GET_PARAM_U8(1);
        THIS_MODEL.animSpeed = g_FieldModelBaseAnimSpeed[THIS_MODEL_ID] / speed;
        THIS_MODEL.animCurrentFrame = (GET_PARAM_U8(2) / speed) << ANIM_FRAME_SHIFT;

        model = &g_FieldModelData->models[g_FieldModelLoaderData[THIS_MODEL_ID].modelEntryIndex];
        anims = GET_ANIMATIONS(model);
        animationLastFrame = anims[g_FieldEntity[THIS_MODEL_ID].activeAnimId].frameCount - 1;
        requestedLastFrame = GET_PARAM_U8(3) / speed;
        if (animationLastFrame < requestedLastFrame) {
            THIS_MODEL.animLastFrame = animationLastFrame;
        } else {
            THIS_MODEL.animLastFrame = requestedLastFrame;
        }

        if (g_FieldCurrentOpcode == OPCODE_CANIM1) {
            g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_PLAY_ONCE_THEN_RESET;
            PC_INC(5);
            return 0;
        }
        g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_PLAY_ONCE_SYNC;
        break;
    }
    case ANIMSTATUS_PLAY_ONCE_SYNC_DONE:
        g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_DEFAULT_LOOP;
        PC_INC(5);
        return 0;
    }
    return 1;
}

// 0xB1 CANM!1 and 0xBC CANM!2 hold the last frame after playback. Only CANM!2 waits.
s32 OpcodeFuncCanmEx(void) {
    FieldModel* model;
    FieldModelAnimation* animations;
    s16 animationLastFrame;
    s16 requestedLastFrame;
    s16 speed;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("canm!", 4);
    }

    if (THIS_MODEL_ID == NO_MODEL) {
        PC_INC(5);
        return 0;
    }

    switch (g_FieldModelAnimStatus[THIS_MODEL_ID]) {
    case ANIMSTATUS_DEFAULT_LOOP:
    case ANIMSTATUS_SCRIPTED_LOOP:
    case ANIMSTATUS_HOLD_FRAME: {
        speed = GET_PARAM_U8(4);
        THIS_MODEL.activeAnimId = GET_PARAM_U8(1);
        THIS_MODEL.animSpeed = g_FieldModelBaseAnimSpeed[THIS_MODEL_ID] / speed;
        // Bug: not divided by the speed, unlike the last frame and the first one of CANIM
        THIS_MODEL.animCurrentFrame = GET_PARAM_U8(2) << ANIM_FRAME_SHIFT;

        model = &g_FieldModelData->models[g_FieldModelLoaderData[THIS_MODEL_ID].modelEntryIndex];
        animations = GET_ANIMATIONS(model);
        animationLastFrame = animations[g_FieldEntity[THIS_MODEL_ID].activeAnimId].frameCount - 1;
        requestedLastFrame = GET_PARAM_U8(3) / speed;
        if (animationLastFrame < requestedLastFrame) {
            THIS_MODEL.animLastFrame = animationLastFrame;
        } else {
            THIS_MODEL.animLastFrame = requestedLastFrame;
        }

        if (g_FieldCurrentOpcode == OPCODE_CANM_EX1) {
            g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_PLAY_ONCE_THEN_HOLD;
            PC_INC(5);
            return 0;
        }
        g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_PLAY_ONCE_SYNC;
        break;
    }
    case ANIMSTATUS_PLAY_ONCE_SYNC_DONE:
        g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_HOLD_FRAME;
        PC_INC(5);
        return 0;
    }
    return 1;
}

s32 OpcodeFuncAnimw(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("animw", 0);
    }

    if (THIS_MODEL_ID == NO_MODEL) {
        PC_INC(1);
        return 0;
    }

    switch (g_FieldModelAnimStatus[THIS_MODEL_ID]) {
    case ANIMSTATUS_PLAY_ONCE_SYNC:
    case ANIMSTATUS_PLAY_ONCE_THEN_RESET:
    case ANIMSTATUS_PLAY_ONCE_THEN_HOLD:
        return 1;
    case ANIMSTATUS_PLAY_ONCE_SYNC_DONE:
        g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_DEFAULT_LOOP;
        break;
    }

    PC_INC(1);
    return 0;
}

s32 OpcodeFuncAnimb(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("animb", 0);
    }

    if (THIS_MODEL_ID != NO_MODEL) {
        THIS_MODEL.animLastFrame = THIS_MODEL.animCurrentFrame >> ANIM_FRAME_SHIFT;
        g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_HOLD_FRAME;
    }
    PC_INC(1);
    return 0;
}

// Movement, facing and model coordinates

// Last frame of the current animation of a model. Needs entryId, model and anims.
#define SET_LAST_FRAME(modelId)                                                                                        \
    entryId = g_FieldModelLoaderData[modelId].modelEntryIndex;                                                         \
    model = &g_FieldModelData->models[entryId];                                                                        \
    anims = GET_ANIMATIONS(model);                                                                                     \
    g_FieldEntityPtr[modelId].animLastFrame = anims[g_FieldEntity[modelId].activeAnimId].frameCount - 1

// Starts walking or running: the animation from its first frame, at normal speed.
#define START_ANIM(entity, modelId, animId)                                                                            \
    (entity).activeAnimId = animId;                                                                                    \
    g_FieldEntityPtr[modelId].animSpeed = ANIM_SPEED_ONE;                                                                \
    g_FieldEntityPtr[modelId].animCurrentFrame = 0;                                                                      \
    SET_LAST_FRAME(modelId)

s32 OpcodeFuncMove(void) {
    FieldEntity* entity;
    FieldModel* model;
    FieldModelAnimation* anims;
    s32 entryId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("move", 5);
    }

    if (THIS_MODEL_ID == NO_MODEL) {
        PC_INC(6);
        return 0;
    }

    THIS_MODEL.actionArg = 0;
    THIS_MODEL.dirLock = 0;
    THIS_MODEL.moveEndX = TO_FIXED(FieldEventReadMemoryS16(1, 2));
    THIS_MODEL.moveEndY = TO_FIXED(FieldEventReadMemoryS16(2, 4));
    entity = &THIS_MODEL;
    if (g_FieldStatePtr->currentFieldScale * 3 < entity->moveSpeed) {
        if (entity->activeAnimId != ANIM_RUN) {
            START_ANIM(*entity, THIS_MODEL_ID, ANIM_RUN);
        }
    } else {
        if (entity->activeAnimId != ANIM_WALK) {
            START_ANIM(*entity, THIS_MODEL_ID, ANIM_WALK);
        }
    }
    g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_SCRIPTED_LOOP;

    if (THIS_MODEL.scriptedMoveMode == SMODE_WALK) {
        switch (THIS_MODEL.actionState) {
        case ACTION_RUNNING:
            return 1;
        case ACTION_DONE:
            THIS_MODEL.scriptedMoveMode = SMODE_NONE;
            THIS_MODEL.actionState = ACTION_START;
            g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_DEFAULT_LOOP;
            PC_INC(6);
            return 0;
        }
    }
    THIS_MODEL.scriptedMoveMode = SMODE_WALK;
    THIS_MODEL.actionState = ACTION_START;
    return 1;
}

s32 OpcodeFuncFmove(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("fmove", 5);
    }

    if (THIS_MODEL_ID == NO_MODEL) {
        PC_INC(6);
        return 0;
    }

    THIS_MODEL.actionArg = 0;
    THIS_MODEL.dirLock = 0;
    THIS_MODEL.moveEndX = TO_FIXED(FieldEventReadMemoryS16(1, 2));
    THIS_MODEL.moveEndY = TO_FIXED(FieldEventReadMemoryS16(2, 4));

    if (THIS_MODEL.scriptedMoveMode == SMODE_WALK) {
        switch (THIS_MODEL.actionState) {
        case ACTION_RUNNING:
            return 1;
        case ACTION_DONE:
            THIS_MODEL.scriptedMoveMode = SMODE_NONE;
            THIS_MODEL.actionState = ACTION_START;
            PC_INC(6);
            return 0;
        }
    }
    THIS_MODEL.scriptedMoveMode = SMODE_WALK;
    THIS_MODEL.actionState = ACTION_START;
    return 1;
}

s32 OpcodeFuncCmove(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("cmove", 5);
    }

    if (THIS_MODEL_ID == NO_MODEL) {
        PC_INC(6);
        return 0;
    }

    THIS_MODEL.actionArg = 0;
    THIS_MODEL.dirLock = 1;
    THIS_MODEL.moveEndX = TO_FIXED(FieldEventReadMemoryS16(1, 2));
    THIS_MODEL.moveEndY = TO_FIXED(FieldEventReadMemoryS16(2, 4));

    if (THIS_MODEL.scriptedMoveMode == SMODE_WALK) {
        switch (THIS_MODEL.actionState) {
        case ACTION_RUNNING:
            return 1;
        case ACTION_DONE:
            THIS_MODEL.dirLock = 0;
            THIS_MODEL.scriptedMoveMode = SMODE_NONE;
            THIS_MODEL.actionState = ACTION_START;
            PC_INC(6);
            return 0;
        }
    }
    THIS_MODEL.scriptedMoveMode = SMODE_WALK;
    THIS_MODEL.actionState = ACTION_START;
    return 1;
}

s32 OpcodeFuncFcfix(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("fcfix", 1);
    }

    if (THIS_MODEL_ID != NO_MODEL) {
        THIS_MODEL.dirLock = GET_PARAM_U8(1);
    }
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncJump(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("jump", 8);
    }

    if (THIS_MODEL_ID == NO_MODEL) {
        PC_INC(11);
        return 0;
    }

    if (THIS_MODEL.scriptedMoveMode == SMODE_JUMP) {
        switch (THIS_MODEL.actionState) {
        case ACTION_RUNNING:
            return 1;
        case ACTION_DONE:
            THIS_MODEL.scriptedMoveMode = SMODE_NONE;
            THIS_MODEL.actionState = ACTION_START;
            PC_INC(11);
            return 0;
        }
    }

    THIS_MODEL.scriptedMoveMode = SMODE_JUMP;
    THIS_MODEL.actionState = ACTION_START;
    THIS_MODEL.moveEndX = TO_FIXED(FieldEventReadMemoryS16(1, 3));
    THIS_MODEL.moveEndY = TO_FIXED(FieldEventReadMemoryS16(2, 5));
    THIS_MODEL.moveEndI = FieldEventReadMemoryS16(3, 7);
    THIS_MODEL.moveSteps = FieldEventReadMemoryS16(4, 9);
    return 1;
}

s32 OpcodeFuncLader(void) {
    u8 modelId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("lader", 8);
    }

    modelId = THIS_MODEL_ID;
    if (modelId == NO_MODEL) {
        PC_INC(15);
        return 0;
    }

    switch (g_FieldEntityPtr[modelId].scriptedMoveMode) {
    case SMODE_LADDER_V:
    case SMODE_LADDER_H:
        switch (g_FieldEntityPtr[modelId].actionState) {
        case ACTION_RUNNING:
            return 1;
        case ACTION_DONE:
            g_FieldEntityPtr[modelId].scriptedMoveMode = SMODE_NONE;
            THIS_MODEL.actionState = ACTION_START;
            PC_INC(15);
            return 0;
        }
        break;
    }

    switch (GET_PARAM_U8(11)) {
    case LADDER_VERTICAL:
        THIS_MODEL.scriptedMoveMode = SMODE_LADDER_V;
        THIS_MODEL.actionArg = 0;
        break;
    case LADDER_VERTICAL_FLIPPED:
        THIS_MODEL.scriptedMoveMode = SMODE_LADDER_V;
        THIS_MODEL.actionArg = 1;
        break;
    case LADDER_HORIZONTAL:
        THIS_MODEL.scriptedMoveMode = SMODE_LADDER_H;
        THIS_MODEL.actionArg = 0;
        break;
    case LADDER_HORIZONTAL_FLIPPED:
        THIS_MODEL.scriptedMoveMode = SMODE_LADDER_H;
        THIS_MODEL.actionArg = 1;
        break;
    }
    THIS_MODEL.actionState = ACTION_START;
    THIS_MODEL.moveEndX = TO_FIXED(FieldEventReadMemoryS16(1, 3));
    THIS_MODEL.moveEndY = TO_FIXED(FieldEventReadMemoryS16(2, 5));
    THIS_MODEL.moveEndZ = TO_FIXED(FieldEventReadMemoryS16(3, 7));
    THIS_MODEL.moveEndI = FieldEventReadMemoryS16(4, 9);
    THIS_MODEL.activeAnimId = GET_PARAM_U8(12);
    THIS_MODEL.animSpeed = g_FieldModelBaseAnimSpeed[THIS_MODEL_ID] / GET_PARAM_U8(14);
    THIS_MODEL.animCurrentFrame = 0;
    {
        FieldModel* entry = &g_FieldModelData->models[g_FieldModelLoaderData[THIS_MODEL_ID].modelEntryIndex];
        FieldModelAnimation* anims = GET_ANIMATIONS(entry);
        THIS_MODEL.animLastFrame = anims[g_FieldEntity[THIS_MODEL_ID].activeAnimId].frameCount - 1;
    }
    g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_DEFAULT_LOOP;
    THIS_MODEL.dir = GET_PARAM_U8(13);
    return 1;
}

s32 OpcodeFuncPmova(void) {
    u8 entityId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("pmova", 1);
    }
    // Bug, also in PDIRA, PTURA and PXYZI: nobody looks for NO_ENTITY, which is past the end of g_EntityToModel
    GET_CHAR_ENTITY(entityId, FIELD_PARTY(GET_PARAM_U8(1)));
    return FieldMoveToEntityUpdate(entityId);
}

s32 OpcodeFuncMova(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mova", 1);
    }
    return FieldMoveToEntityUpdate(GET_PARAM_U8(1));
}

static s32 FieldMoveToEntityUpdate(u8 entityId) {
    FieldModel* model;
    FieldModelAnimation* anims;
    s32 entryId;
    u8 modelId;
    u8 targetModelId;

    if (THIS_MODEL_ID == NO_MODEL || (targetModelId = g_EntityToModel[entityId]) == NO_MODEL) {
        PC_INC(2);
        return 0;
    }

    THIS_MODEL.actionArg = g_FieldEntityPtr[targetModelId].solidRange;
    THIS_MODEL.dirLock = 0;
    THIS_MODEL.moveEndX = ENTITY_MODEL(entityId).posX;
    THIS_MODEL.moveEndY = ENTITY_MODEL(entityId).posY;

    if (THIS_MODEL.scriptedMoveMode == SMODE_WALK) {
        switch (THIS_MODEL.actionState) {
        case ACTION_RUNNING:
            if (g_FieldStatePtr->currentFieldScale * 3 < THIS_MODEL.moveSpeed) {
                if (THIS_MODEL.activeAnimId != ANIM_RUN) {
                    THIS_MODEL.activeAnimId = ANIM_RUN;
                    THIS_MODEL.animSpeed = ANIM_SPEED_ONE;
                    THIS_MODEL.animCurrentFrame = 0;

                    modelId = THIS_MODEL_ID;
                    SET_LAST_FRAME(modelId);
                }
            } else if (THIS_MODEL.activeAnimId != ANIM_WALK) {
                THIS_MODEL.activeAnimId = ANIM_WALK;
                THIS_MODEL.animSpeed = ANIM_SPEED_ONE;
                THIS_MODEL.animCurrentFrame = 0;

                modelId = THIS_MODEL_ID;
                SET_LAST_FRAME(modelId);
            }
            g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_SCRIPTED_LOOP;
            return 1;
        case ACTION_DONE:
            THIS_MODEL.scriptedMoveMode = SMODE_NONE;
            g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_DEFAULT_LOOP;
            PC_INC(2);
            return 0;
        }
    }
    THIS_MODEL.scriptedMoveMode = SMODE_WALK;
    THIS_MODEL.actionState = ACTION_START;
    return 1;
}

s32 OpcodeFuncDira(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("dira", 1);
    }
    return FieldEventSetDirByEntityId(GET_PARAM_U8(1));
}

s32 OpcodeFuncPdira(void) {
    u8 entityId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("pdira", 1);
    }
    GET_CHAR_ENTITY(entityId, FIELD_PARTY(GET_PARAM_U8(1)));
    return FieldEventSetDirByEntityId(entityId);
}

static s32 FieldEventSetDirByEntityId(s16 entityId) {
    VECTOR start;
    VECTOR target;
    s32 distance;

    if (THIS_MODEL_ID == NO_MODEL || g_EntityToModel[entityId] == NO_MODEL) {
        PC_INC(2);
        return 0;
    }
    start.vx = FROM_FIXED(THIS_MODEL.posX);
    start.vy = FROM_FIXED(THIS_MODEL.posY);
    start.vz = FROM_FIXED(THIS_MODEL.posZ);
    target.vx = FROM_FIXED(ENTITY_MODEL(entityId).posX);
    target.vy = FROM_FIXED(ENTITY_MODEL(entityId).posY);
    target.vz = FROM_FIXED(ENTITY_MODEL(entityId).posZ);
    if (start.vx == target.vx && start.vy == target.vy) {
        start.vx++;
    }
    THIS_MODEL.dir = FieldEntityDirByVec(&start, &target, &distance);
    THIS_MODEL.turnType = OMODE_INSTANT;
    THIS_MODEL.turnStep = 0;
    PC_INC(2);
    return 1;
}

s32 OpcodeFuncTura(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("tura", 3);
    }
    return FieldEntityTurnToEntity(GET_PARAM_U8(1));
}

s32 OpcodeFuncPtura(void) {
    u8 entityId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("ptura", 3);
    }
    GET_CHAR_ENTITY(entityId, FIELD_PARTY(GET_PARAM_U8(1)));
    return FieldEntityTurnToEntity(entityId);
}

static s32 FieldEntityTurnToEntity(s16 entityId) {
    VECTOR start;
    VECTOR target;
    s32 distance;
    s16 diff;
    s16 magnitude;
    s16 end;
    s16 begin;

    if (THIS_MODEL_ID == NO_MODEL || g_EntityToModel[entityId] == NO_MODEL) {
        PC_INC(4);
        return 0;
    }
    if (THIS_MODEL.turnType == OMODE_DONE) {
        THIS_MODEL.turnType = OMODE_INSTANT;
        THIS_MODEL.turnStep = 0;
        THIS_MODEL.turnSteps = 0;
        PC_INC(4);
        return 0;
    }
    // Bug, also in TURN and TURNR: TurnStep is not set back, so a turn that replaces an unfinished one starts in the
    // middle
    if (THIS_MODEL.turnStep == 0 || THIS_MODEL.turnType != OMODE_SMOOTH || THIS_MODEL.turnSteps != GET_PARAM_U8(2)) {
        THIS_MODEL.turnStart = THIS_MODEL.dir;
        THIS_MODEL.turnType = OMODE_SMOOTH;
        THIS_MODEL.turnSteps = GET_PARAM_U8(2);
        start.vx = FROM_FIXED(THIS_MODEL.posX);
        start.vy = FROM_FIXED(THIS_MODEL.posY);
        start.vz = FROM_FIXED(THIS_MODEL.posZ);
        target.vx = FROM_FIXED(ENTITY_MODEL(entityId).posX);
        target.vy = FROM_FIXED(ENTITY_MODEL(entityId).posY);
        target.vz = FROM_FIXED(ENTITY_MODEL(entityId).posZ);
        if (start.vx == target.vx && start.vy == target.vy) {
            start.vx++;
        }
        THIS_MODEL.turnEnd = FieldEntityDirByVec(&start, &target, &distance);
        switch (GET_PARAM_U8(3)) {
        case TURN_SHORTEST:
            end = THIS_MODEL.turnEnd;
            begin = THIS_MODEL.turnStart;
            diff = end - begin;
            magnitude = diff;
            if (diff < 0) {
                magnitude = ~diff + 1; // "-diff" does not match, here and in the other turns
            }
            if (magnitude > FULL_TURN / 2) {
                if (end > begin) {
                    THIS_MODEL.turnEnd = end - FULL_TURN;
                } else {
                    THIS_MODEL.turnEnd = end + FULL_TURN;
                }
            }
            break;
        case TURN_LEFT:
            if (THIS_MODEL.dir < THIS_MODEL.turnEnd) {
                THIS_MODEL.turnEnd -= FULL_TURN;
            }
            break;
        case TURN_RIGHT:
            if (THIS_MODEL.turnEnd < THIS_MODEL.dir) {
                THIS_MODEL.turnEnd += FULL_TURN;
            }
            break;
        }
    }
    return 1;
}

s32 OpcodeFuncOfst(void) {
    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            switch (GET_PARAM_U8(3)) {
            case OMODE_INSTANT:
                DebugPrintOpcode("ofstd", 5);
                break;
            case OMODE_LINEAR:
                DebugPrintOpcode("ofstl", 5);
                break;
            case OMODE_SMOOTH:
                DebugPrintOpcode("ofstc", 5);
                break;
            }
        }

        THIS_MODEL.offsetStep = 0;
        THIS_MODEL.offsetSteps = FieldEventReadMemoryS16(4, 10);
        THIS_MODEL.offsetEndX = FieldEventReadMemoryS16(1, 4);
        THIS_MODEL.offsetEndY = FieldEventReadMemoryS16(2, 6);
        THIS_MODEL.offsetEndZ = FieldEventReadMemoryS16(3, 8);

        if (THIS_MODEL.offsetType = GET_PARAM_U8(3)) {
            THIS_MODEL.offsetStartX = THIS_MODEL.offsetX;
            THIS_MODEL.offsetStartY = THIS_MODEL.offsetY;
            THIS_MODEL.offsetStartZ = THIS_MODEL.offsetZ;
        } else {
            THIS_MODEL.offsetX = THIS_MODEL.offsetEndX;
            THIS_MODEL.offsetY = THIS_MODEL.offsetEndY;
            THIS_MODEL.offsetZ = THIS_MODEL.offsetEndZ;
        }
    }
    PC_INC(12);
    return 0;
}

s32 OpcodeFuncOfstw(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("ofstw", 0);
    }
    if (THIS_MODEL_ID == NO_MODEL) {
        PC_INC(1);
        return 0;
    }
    if (THIS_MODEL.offsetType == OMODE_INSTANT || THIS_MODEL.offsetType == OMODE_DONE) {
        THIS_MODEL.offsetType = OMODE_INSTANT;
        THIS_MODEL.offsetStep = 0;
        THIS_MODEL.offsetSteps = 0;
        PC_INC(1);
        return 0;
    }
    return 1;
}

s32 OpcodeFuncTurnw(void) {
    if (THIS_MODEL_ID == NO_MODEL) {
        PC_INC(1);
        return 0;
    }
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("turnw", 0);
    }

    switch (THIS_MODEL.turnType) {
    case OMODE_INSTANT:
        PC_INC(1);
        return 0;
    case OMODE_DONE:
        THIS_MODEL.turnType = OMODE_INSTANT;
        THIS_MODEL.turnStep = 0;
        THIS_MODEL.turnSteps = 0;
        PC_INC(1);
        return 0;
    default:
        return 1;
    }
}

s32 OpcodeFuncTurn(void) {
    s16 end;

    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            switch (GET_PARAM_U8(5)) {
            case OMODE_LINEAR:
                DebugPrintOpcode("turn", 5);
                break;
            case OMODE_SMOOTH:
                DebugPrintOpcode("turnc", 5);
                break;
            }
        }
        if (THIS_MODEL.turnType == OMODE_DONE) {
            THIS_MODEL.turnType = OMODE_INSTANT;
            THIS_MODEL.turnStep = 0;
            THIS_MODEL.turnSteps = 0;
            PC_INC(6);
            return 0;
        }
        end = FieldEventReadMemoryS16(2, 2);
        if (THIS_MODEL.turnStep != 0 && end == THIS_MODEL.turnEnd && THIS_MODEL.turnType == GET_PARAM_U8(5) &&
            THIS_MODEL.turnSteps == GET_PARAM_U8(4)) {
            return 1;
        }
        THIS_MODEL.turnStart = THIS_MODEL.dir;
        THIS_MODEL.turnType = GET_PARAM_U8(5);
        THIS_MODEL.turnSteps = GET_PARAM_U8(4);
        THIS_MODEL.turnEnd = end;
    } else {
        PC_INC(6);
        return 0;
    }
    return 1;
}

s32 OpcodeFuncTurnr(void) {
    s16 diff;

    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            switch (GET_PARAM_U8(5)) {
            case OMODE_LINEAR:
                if (GET_PARAM_U8(3)) {
                    DebugPrintOpcode("turnl", 5);
                } else {
                    DebugPrintOpcode("turnr", 5);
                }
                break;
            case OMODE_SMOOTH:
                if (GET_PARAM_U8(3)) {
                    DebugPrintOpcode("trnlc", 5);
                } else {
                    DebugPrintOpcode("trnrc", 5);
                }
                break;
            }
        }

        if (THIS_MODEL.turnType == OMODE_DONE) {
            THIS_MODEL.turnType = OMODE_INSTANT;
            THIS_MODEL.turnStep = 0;
            THIS_MODEL.turnSteps = 0;
            PC_INC(6);
            return 0;
        }
        if (THIS_MODEL.turnStep == 0 || THIS_MODEL.turnType != GET_PARAM_U8(5) ||
            THIS_MODEL.turnSteps != GET_PARAM_U8(4)) {
            THIS_MODEL.turnStart = THIS_MODEL.dir;
            THIS_MODEL.turnType = GET_PARAM_U8(5);
            THIS_MODEL.turnSteps = GET_PARAM_U8(4);
            THIS_MODEL.turnEnd = FieldEventReadMemoryU8(2, 2);
            switch (GET_PARAM_U8(3)) {
            case TURN_SHORTEST:
                diff = THIS_MODEL.turnEnd - THIS_MODEL.turnStart;
                if (diff < 0) {
                    diff = ~diff + 1;
                }
                if (diff > FULL_TURN / 2) {
                    if (THIS_MODEL.turnEnd > THIS_MODEL.turnStart) {
                        THIS_MODEL.turnEnd -= FULL_TURN;
                        return 1;
                    }
                    THIS_MODEL.turnEnd += FULL_TURN;
                }
                break;
            case TURN_LEFT:
                if (THIS_MODEL.dir < THIS_MODEL.turnEnd) {
                    THIS_MODEL.turnEnd -= FULL_TURN;
                }
                break;
            case TURN_RIGHT:
                if (THIS_MODEL.turnEnd < THIS_MODEL.dir) {
                    THIS_MODEL.turnEnd += FULL_TURN;
                }
                break;
            }
        }
    } else {
        PC_INC(6);
        return 0;
    }
    return 1;
}

s32 OpcodeFuncDir(void) {
    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("dir", 2);
        }
        THIS_MODEL.dir = FieldEventReadMemoryU8(2, 2);
        THIS_MODEL.turnType = OMODE_INSTANT;
        THIS_MODEL.turnStep = 0;
        PC_INC(3);
        return 1;
    }
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncSlidr(void) {
    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("slidR", 2);
        }
        THIS_MODEL.solidRange = FieldEventReadMemoryU8(2, 2) * g_FieldStatePtr->currentFieldScale / FIELD_SCALE_ONE;
    }
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncSldr2(void) {
    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("sldR2", 3);
        }
        THIS_MODEL.solidRange = FieldEventReadMemoryS16(2, 2) * g_FieldStatePtr->currentFieldScale / FIELD_SCALE_ONE;
    }
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncTalkr(void) {
    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("talkR", 2);
        }
        THIS_MODEL.talkRange = FieldEventReadMemoryU8(2, 2) * g_FieldStatePtr->currentFieldScale / FIELD_SCALE_ONE;
    }
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncTlkr2(void) {
    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("tlkR2", 3);
        }
        THIS_MODEL.talkRange = FieldEventReadMemoryS16(2, 2) * g_FieldStatePtr->currentFieldScale / FIELD_SCALE_ONE;
    }
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncMsped(void) {
    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("msped", 3);
        }
        THIS_MODEL.moveSpeed = FieldEventReadMemoryS16(2, 2) * g_FieldStatePtr->currentFieldScale / FIELD_SCALE_ONE;
    }
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncAsped(void) {
    s16 speed;
    u8 modelId;

    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("asped", 3);
        }
        speed = FieldEventReadMemoryS16(2, 2);
        modelId = THIS_MODEL_ID;
        g_FieldEntityPtr[modelId].animSpeed = speed;
        g_FieldModelBaseAnimSpeed[modelId] = speed;
    }
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncGtdir(void) {
    u8 entityId = GET_PARAM_U8(2);

    if (g_EntityToModel[entityId] != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("gtdir", 3);
        }
        FieldEventWriteMemoryU8(2, 3, ENTITY_MODEL(entityId).dir);
    }
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncPgtdr(void) {
    u8 partyId = GET_PARAM_U8(2);
    u8 charId;
    u8 entityId;

    if (partyId < NUM_PARTY) {
        charId = FIELD_PARTY(partyId);
        if (charId != CHAR_EMPTY) {
            entityId = g_CharIdToEntity[charId];
            if (entityId != NO_ENTITY && g_EntityToModel[entityId] != NO_MODEL) {
                if (g_DebugLevel & DEBUG_ANY) {
                    DebugPrintOpcode("pgtdr", 3);
                }
                FieldEventWriteMemoryU8(2, 3, ENTITY_MODEL(entityId).dir);
            }
        }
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
        FieldEventWriteMemoryS16(2, 3, ENTITY_MODEL(entityId).posI);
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
        FieldEventWriteMemoryS16(1, 3, FIXED_TO_S16(ENTITY_MODEL(entityId).posX));
        FieldEventWriteMemoryS16(2, 4, FIXED_TO_S16(ENTITY_MODEL(entityId).posY));
    }
    PC_INC(5);
    return 0;
}

s32 OpcodeFuncAxyzi(void) {
    u8 entityId = GET_PARAM_U8(3);

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("axyzi", 7);
    }
    if (g_EntityToModel[entityId] != NO_MODEL) {
        FieldEventWriteMemoryS16(1, 4, FIXED_TO_S16(ENTITY_MODEL(entityId).posX));
        FieldEventWriteMemoryS16(2, 5, FIXED_TO_S16(ENTITY_MODEL(entityId).posY));
        FieldEventWriteMemoryS16(3, 6, FIXED_TO_S16(ENTITY_MODEL(entityId).posZ));
        FieldEventWriteMemoryS16(4, 7, ENTITY_MODEL(entityId).posI);
    }
    PC_INC(8);
    return 0;
}

s32 OpcodeFuncPxyzi(void) {
    u8 partyId = GET_PARAM_U8(3);
    u8 charId;
    u8 entityId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("pxyzi", 7);
    }
    if (partyId < NUM_PARTY) {
        charId = FIELD_PARTY(partyId);
        if (charId < NUM_CHARACTERS) {
            entityId = g_CharIdToEntity[charId];
            if (g_EntityToModel[entityId] != NO_MODEL) {
                FieldEventWriteMemoryS16(1, 4, FIXED_TO_S16(ENTITY_MODEL(entityId).posX));
                FieldEventWriteMemoryS16(2, 5, FIXED_TO_S16(ENTITY_MODEL(entityId).posY));
                FieldEventWriteMemoryS16(3, 6, FIXED_TO_S16(ENTITY_MODEL(entityId).posZ));
                FieldEventWriteMemoryS16(4, 7, ENTITY_MODEL(entityId).posI);
            }
        }
    }
    PC_INC(8);
    return 0;
}

// 0xA4  VISI shows the model only for a value of 1.
s32 OpcodeFuncVisi(void) {
    u8 modelId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("visi", 1);
    }
    modelId = THIS_MODEL_ID;
    if (modelId != NO_MODEL) {
        g_FieldEntityPtr[modelId].visible = GET_PARAM_U8(1);
    }
    PC_INC(2);
    return 0;
}

// 0x7E  TLKON enables conversation only for a value of 0.
s32 OpcodeFuncTlkon(void) {
    u8 modelId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("tlkon", 1);
    }
    modelId = THIS_MODEL_ID;
    if (modelId != NO_MODEL) {
        g_FieldEntityPtr[modelId].talkOff = GET_PARAM_U8(1);
    }
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncXyzi(void) {
    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("xyzi", 8);
        }
        THIS_MODEL.posX = TO_FIXED(FieldEventReadMemoryS16(1, 3));
        THIS_MODEL.posY = TO_FIXED(FieldEventReadMemoryS16(2, 5));
        THIS_MODEL.posZ = TO_FIXED(FieldEventReadMemoryS16(3, 7));
        THIS_MODEL.posI = FieldEventReadMemoryS16(4, 9);
    }
    PC_INC(11);
    return 1;
}

s32 OpcodeFuncXyz(void) {
    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("xyz", 8);
        }
        THIS_MODEL.posX = TO_FIXED(FieldEventReadMemoryS16(1, 3));
        THIS_MODEL.posY = TO_FIXED(FieldEventReadMemoryS16(2, 5));
        THIS_MODEL.posZ = TO_FIXED(FieldEventReadMemoryS16(3, 7));
    }
    PC_INC(9);
    return 1;
}

s32 OpcodeFuncXyi(void) {
    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("xyi", 8);
        }
        THIS_MODEL.posX = TO_FIXED(FieldEventReadMemoryS16(1, 3));
        THIS_MODEL.posY = TO_FIXED(FieldEventReadMemoryS16(2, 5));
        THIS_MODEL.posI = FieldEventReadMemoryS16(3, 7);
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

s32 OpcodeFuncMpnam(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mpnam", 1);
    }
    CopyDialogToMapName(GET_PARAM_U8(1));
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncAsk(void) {
    s16 selectedLine;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("ask", 6);
    }
    selectedLine = FieldEventReadMemoryU8(2, 6);
    if (DialogUpdateAsk(GET_PARAM_U8(2), GET_PARAM_U8(3), GET_PARAM_U8(4), GET_PARAM_U8(5), &selectedLine)) {
        FieldEventWriteMemoryU8(2, 6, selectedLine);
        g_FieldStatePtr->characterLock = g_CharacterLock;
        PC_INC(7);
        return 0;
    }
    FieldEventWriteMemoryU8(2, 6, selectedLine);
    g_FieldStatePtr->characterLock = 1;
    return 1;
}

s32 OpcodeFuncWclsEx(void) {
    s16 window;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wcls!", 0);
    }
    window = GET_PARAM_U8(1);
    if (g_WindowToEntity[window] == NO_ENTITY) {
        PC_INC(2);
        return 0;
    }
    DialogClose(window);
    DialogUpdateMessage(window, 0);
    return 1;
}

s32 OpcodeFuncWsizw(void) {
    s16 window;
    u8 entityId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wsizw", 8);
    }
    window = GET_PARAM_U8(1);
    entityId = g_WindowToEntity[window];
    if (entityId == NO_ENTITY) {
        return OpcodeFuncWsize();
    }
    if (entityId == g_CurrentEntity) {
        DialogClose(window);
        DialogUpdateMessage(window, 0);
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
    DialogSetHeight(GET_PARAM_U8(1), (GET_PARAM_U8(2) * DIALOG_LINE_HEIGHT) | WINDOW_BORDER);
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
    if (DialogClose(GET_PARAM_U8(1)) != 0) {
        PC_INC(2);
        return 0;
    }
    return 1;
}

s32 OpcodeFuncWmode(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wmode", 3);
    }
    DialogSetStyleAndFlags(GET_PARAM_U8(1), GET_PARAM_U8(2), GET_PARAM_U8(3));
    PC_INC(4);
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

// 0x76  PLUS!  Dest += Oper, 8 bits, stops at 255
s32 OpcodeFuncPlusEx(void) {
    s16 sum;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("plus!", 3);
    }
    sum = FieldEventReadMemoryU8(1, 2) + FieldEventReadMemoryU8(2, 3);
    if (sum > 255) {
        sum = 255;
    }
    FieldEventWriteMemoryU8(1, 2, sum);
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

// 0x77  PLS2!  Dest += Oper, 16 bits, stops at 32767
// Negative overflow still wraps.
s32 OpcodeFuncPls2Ex(void) {
    s32 sum;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("pls2!", 3);
    }
    sum = FieldEventReadMemoryS16(1, 2) + FieldEventReadMemoryS16(2, 3);
    if (sum > 32767) {
        sum = 32767;
    }
    FieldEventWriteMemoryS16(1, 2, sum);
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

// 0x78  MINS!  Dest -= Oper, 8 bits, stops at 0
s32 OpcodeFuncMinsEx(void) {
    s16 differ;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mins!", 3);
    }
    differ = FieldEventReadMemoryU8(1, 2) - FieldEventReadMemoryU8(2, 3);
    if (differ < 0) {
        differ = 0;
    }
    FieldEventWriteMemoryU8(1, 2, differ);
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

// 0x79  MNS2!  Dest -= Oper, 16 bits
// Original bug: every difference at or below 32767 becomes 0x8000, even positive values.
s32 OpcodeFuncMns2Ex(void) {
    s32 differ;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mns2!", 3);
    }
    differ = FieldEventReadMemoryS16(1, 2) - FieldEventReadMemoryS16(2, 3);
    if (differ <= 0x7FFF) {
        differ = 0x8000;
    }
    FieldEventWriteMemoryS16(1, 2, differ);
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

// 0x8C  DIV2  Dest /= Oper, 16 bits, rounded towards 0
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

// 0x8E  REMA2  Dest %= Oper, 16 bits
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

// 0x7A  INC!  Dest++, 8 bits, stops at 255
s32 OpcodeFuncIncEx(void) {
    s16 result;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("inc!", 2);
    }
    result = FieldEventReadMemoryU8(2, 2) + 1;
    if (result >= 256) {
        result = 255;
    }
    FieldEventWriteMemoryU8(2, 2, result);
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

// 0x7B  INC2!  Dest++, 16 bits, stops at 32767
s32 OpcodeFuncInc2Ex(void) {
    s32 sum;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("inc2!", 3);
    }
    sum = FieldEventReadMemoryS16(2, 2) + 1;
    if (sum > 32767) {
        sum = 32767;
    }
    FieldEventWriteMemoryS16(2, 2, sum);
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

// 0x7C  DEC!  Dest--, 8 bits, stops at 0
s32 OpcodeFuncDecEx(void) {
    s16 differ;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("dec!", 2);
    }
    differ = FieldEventReadMemoryU8(2, 2) - 1;
    if (differ < 0) {
        differ = 0;
    }
    FieldEventWriteMemoryU8(2, 2, differ);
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

// 0x7D  DEC2!  Dest--, 16 bits
// Original bug: the result always fits below 32768, so this always writes 0x8000.
s32 OpcodeFuncDec2Ex(void) {
    s32 result;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("dec2!", 3);
    }
    result = FieldEventReadMemoryS16(2, 2) - 1;
    if (result <= 0x7FFF) {
        result = 0x8000;
    }
    FieldEventWriteMemoryS16(2, 2, result);
    PC_INC(3);
    return 0;
}

// 0x99  RANDM  a random byte into Dest
s32 OpcodeFuncRandm(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("randm", 2);
    }
    g_RandomTableIndex += g_RandomTableStep;
    FieldEventWriteMemoryU8(2, 2, g_RandomTable[g_RandomTableIndex]);
    PC_INC(3);
    return 0;
}

// 0x7F  RDMSD  seed the random numbers of RANDM
// The low four bits of the seed set the step through the random table.
s32 OpcodeFuncRdmsd(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("rdmsd", 2);
    }
    g_RandomTableStep = (FieldEventReadMemoryU8(2, 2) << 4) + 1;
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

// BGROL and BGROL2 shift, they do not rotate: past either end nothing of the group is shown.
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
    if (g_MovieLock) {
        PC_INC(2);
        return 0;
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
    g_PosCursorDisabled = 1;
    if (g_MovieLock) {
        g_LockedMovieFrame = 0;
        PC_INC(1);
        return 0;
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
    case EVTCMD_ABORT_MOVIE:
        PC_INC(1);
        return 0;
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
    if (g_MovieLock) {
        FieldEventWriteMemoryS16(2, 2, g_LockedMovieFrame);
        g_LockedMovieFrame++;
        PC_INC(3);
        return 0;
    }
    FieldEventWriteMemoryS16(2, 2, g_FieldStatePtr->currentMovieFrame);
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncMpjpo(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mpjpo", 0);
    }
    g_FieldStatePtr->mapJumpDisabled = GET_PARAM_U8(1);
    PC_INC(2);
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

s32 OpcodeFuncScrlc(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("scrlc", 0);
    }
    g_FieldStatePtr->cameraScrollMode = GET_PARAM_U8(4);
    g_FieldStatePtr->cameraScrollTargetId = g_FieldStatePtr->pcModelId;
    g_FieldStatePtr->cameraScrollNumSteps = FieldEventReadMemoryS16(2, 2);
    g_FieldStatePtr->cameraScrollState = SCRLST_INIT;
    PC_INC(5);
    return 0;
}

s32 OpcodeFuncScrla(void) {
    u8 entityId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("scrla", 0);
    }
    entityId = GET_PARAM_U8(4);
    if (g_EntityToModel[entityId] != NO_MODEL) {
        g_FieldStatePtr->cameraScrollMode = GET_PARAM_U8(5);
        g_FieldStatePtr->cameraScrollTargetId = g_EntityToModel[entityId];
        g_FieldStatePtr->cameraScrollNumSteps = FieldEventReadMemoryS16(2, 2);
        g_FieldStatePtr->cameraScrollState = SCRLST_INIT;
    }
    PC_INC(6);
    return 0;
}

s32 OpcodeFuncScrlp(void) {
    s32 charId;
    s16 entityId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("scrlp", 0);
    }
    charId = FIELD_PARTY(GET_PARAM_U8(4));
    GET_CHAR_ENTITY(entityId, charId);
    // Bug: NO_ENTITY is not tested, it reads behind the end of the table.
    if (g_EntityToModel[entityId] != NO_MODEL) {
        g_FieldStatePtr->cameraScrollMode = GET_PARAM_U8(5);
        g_FieldStatePtr->cameraScrollTargetId = g_EntityToModel[entityId];
        g_FieldStatePtr->cameraScrollNumSteps = FieldEventReadMemoryS16(2, 2);
        g_FieldStatePtr->cameraScrollState = SCRLST_INIT;
    }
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
        switch (g_FieldStatePtr->cameraScrollMode) {
        case SCRL_TO_ENTITY_INSTANT:
        case SCRL_TO_ENTITY_LINEAR:
        case SCRL_TO_ENTITY_SMOOTH:
            g_FieldStatePtr->cameraScrollMode = SCRL_TO_ENTITY_INSTANT;
            break;
        case SCRL_TO_COORDS_LINEAR:
        case SCRL_TO_COORDS_SMOOTH:
            g_FieldStatePtr->cameraScrollMode = SCRL_TO_COORDS_INSTANT;
            break;
        }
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
    FieldEventRectClear(&rect);
    rect.y = FieldEventReadMemoryU8(1, 2) + PALETTE_VRAM_Y;
    rect.x = 0;
    rect.w = GET_PARAM_U8(4) + 1;
    rect.h = 1;
    StoreImage(&rect, (u_long*)&g_FieldPaletteBuffer[FieldEventReadMemoryU8(2, 3)][0]);
    PC_INC(5);
    return 0;
}

s32 OpcodeFuncStpls(void) {
    RECT rect;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("stpls", 4);
    }
    FieldEventRectClear(&rect);
    rect.y = GET_PARAM_U8(1) + PALETTE_VRAM_Y;
    rect.x = GET_PARAM_U8(3);
    rect.w = GET_PARAM_U8(4) + 1;
    rect.h = 1;
    StoreImage(&rect, (u_long*)&g_FieldPaletteBuffer[GET_PARAM_U8(2)][rect.x]);
    PC_INC(5);
    return 0;
}

s32 OpcodeFuncLdpal(void) {
    RECT rect;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("ldpal", 4);
    }
    FieldEventRectClear(&rect);
    rect.y = FieldEventReadMemoryU8(2, 3) + PALETTE_VRAM_Y;
    rect.x = 0;
    rect.w = GET_PARAM_U8(4) + 1;
    rect.h = 1;
    LoadImage(&rect, (u_long*)&g_FieldPaletteBuffer[FieldEventReadMemoryU8(1, 2)][0]);
    PC_INC(5);
    return 0;
}

s32 OpcodeFuncLdpls(void) {
    RECT rect;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("ldpls", 4);
    }
    FieldEventRectClear(&rect);
    rect.y = GET_PARAM_U8(2) + PALETTE_VRAM_Y;
    rect.x = GET_PARAM_U8(3);
    rect.w = GET_PARAM_U8(4) + 1;
    rect.h = 1;
    LoadImage(&rect, (u_long*)&g_FieldPaletteBuffer[GET_PARAM_U8(1)][rect.x]);
    PC_INC(5);
    return 0;
}

static void FieldEventRectClear(RECT* rect) { rect->h = rect->w = rect->y = rect->x = 0; }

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
    return 0;
}

s32 OpcodeFuncCppal2(void) {
    s16 len;
    s16 srcOffs, dstOffs;
    u8 src, dst;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("cppal", 7);
    }
    len = FieldEventReadMemoryU8(4, 7) + 1;
    src = GET_PARAM_U8(3);
    dst = GET_PARAM_U8(4);
    srcOffs = FieldEventReadMemoryU8(1, 5);
    dstOffs = FieldEventReadMemoryU8(2, 6);
    len += srcOffs;
    for (; srcOffs < len; srcOffs++, dstOffs++) {
        g_FieldPaletteBuffer[dst][dstOffs] = g_FieldPaletteBuffer[src][srcOffs];
    }
    PC_INC(8);
    return 0;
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
    // Bug: "end" is the count already, so both loops copy one colour too many
    for (srcIndex = 0, dstIndex = rotation; dstIndex <= end; srcIndex++, dstIndex++) {
        g_FieldPaletteBuffer[dst][dstIndex] = g_FieldPaletteBuffer[src][srcIndex];
    }
    for (srcIndex = end - rotation, dstIndex = 0; srcIndex <= end; srcIndex++, dstIndex++) {
        g_FieldPaletteBuffer[dst][dstIndex] = g_FieldPaletteBuffer[src][srcIndex];
    }
    PC_INC(7);
    return 0;
}

s32 OpcodeFuncRtpal2(void) {
    s16 start, end, rotation;
    s16 srcIndex, dstIndex;
    u8 src, dst;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("rtpal", 7);
    }
    end = FieldEventReadMemoryU8(4, 7) + 1;
    src = GET_PARAM_U8(3);
    dst = GET_PARAM_U8(4);
    start = FieldEventReadMemoryU8(1, 5);
    rotation = FieldEventReadMemoryU8(2, 6);
    end += start;
    // Bug: one colour too many as in RTPAL, and the first loop writes from "rotation", not "start + rotation"
    for (srcIndex = start, dstIndex = rotation; dstIndex <= end; srcIndex++, dstIndex++) {
        g_FieldPaletteBuffer[dst][dstIndex] = g_FieldPaletteBuffer[src][srcIndex];
    }
    for (srcIndex = end - rotation, dstIndex = start; srcIndex <= end; srcIndex++, dstIndex++) {
        g_FieldPaletteBuffer[dst][dstIndex] = g_FieldPaletteBuffer[src][srcIndex];
    }
    PC_INC(8);
    return 0;
}

// Each colour packs three 5-bit channels beneath COLOR_STP. Unlike SAMPLER, a nonzero
// source that becomes zero gets COLOR_STP so that the resulting black stays visible.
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
        if (g_FieldPaletteBuffer[dst][i] == 0) {
            if (color) {
                g_FieldPaletteBuffer[dst][i] = COLOR_STP;
            }
        }
    }
    PC_INC(10);
    return 0;
}

s32 OpcodeFuncAdpal2(void) {
    s16 i, start, count;
    s16 red, green, blue;
    s16 redDelta, greenDelta, blueDelta;
    u8 src, dst;
    u16 color;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("adpal", 8);
    }
    count = FieldEventReadMemoryU8(6, 10) + 1;
    src = GET_PARAM_U8(4);
    dst = GET_PARAM_U8(5);
    start = FieldEventReadMemoryU8(1, 6);
    blueDelta = FieldEventReadMemoryU8(2, 7);
    greenDelta = FieldEventReadMemoryU8(3, 8);
    redDelta = FieldEventReadMemoryU8(4, 9);
    SIGN_EXTEND(blueDelta);
    SIGN_EXTEND(greenDelta);
    SIGN_EXTEND(redDelta);
    count += start;
    for (i = start; i < count; i++) {
        color = g_FieldPaletteBuffer[src][i];
        red = (color & COLOR_CHANNEL_MAX) + redDelta;
        CLAMP_COLOR(red);
        green = ((color >> 5) & COLOR_CHANNEL_MAX) + greenDelta;
        CLAMP_COLOR(green);
        blue = ((color >> 10) & COLOR_CHANNEL_MAX) + blueDelta;
        CLAMP_COLOR(blue);
        g_FieldPaletteBuffer[dst][i] = (blue << 10) | (green << 5) | red | (color & COLOR_STP);
        if (g_FieldPaletteBuffer[dst][i] == 0) {
            if (color) {
                g_FieldPaletteBuffer[dst][i] = COLOR_STP;
            }
        }
    }
    PC_INC(11);
    return 0;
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
    // Each component doubles before scaling. Green and blue also include the top bit
    // of the preceding component. At a scale of 64 the extra bit disappears in the shift.
    // Bug: the masks of green and blue also take in the highest bit of the component below. MPPAL2 has the same.
    for (i = 0; i < count; i++) {
        color = g_FieldPaletteBuffer[src][i];
        if (color) {
            red = (color << 1) & 0x3E;
            red = (redScale * red) >> 7;
            green = (color >> 4) & 0x3F;
            green = (greenScale * green) >> 7;
            blue = (color >> 9) & 0x3F;
            blue = (blueScale * blue) >> 7;
            LIMIT_COLOR(blue);
            LIMIT_COLOR(green);
            LIMIT_COLOR(red);
            g_FieldPaletteBuffer[dst][i] = (blue << 10) | (green << 5) | red | (color & COLOR_STP);
            if (!g_FieldPaletteBuffer[dst][i]) {
                g_FieldPaletteBuffer[dst][i] = COLOR_STP;
            }
        }
    }
    PC_INC(10);
    return 0;
}

s32 OpcodeFuncMppal2(void) {
    s16 i, start, count;
    u16 red, green, blue;
    u16 redScale, greenScale, blueScale;
    u8 src, dst;
    u16 color;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mppal", 8);
    }
    count = FieldEventReadMemoryU8(6, 10) + 1;
    src = GET_PARAM_U8(4);
    dst = GET_PARAM_U8(5);
    start = FieldEventReadMemoryU8(1, 6);
    blueScale = FieldEventReadMemoryU8(2, 7);
    greenScale = FieldEventReadMemoryU8(3, 8);
    redScale = FieldEventReadMemoryU8(4, 9);
    count += start;
    for (i = start; i < count; i++) {
        color = g_FieldPaletteBuffer[src][i];
        if (color) {
            red = (color << 1) & 0x3E;
            red = (redScale * red) >> 7;
            green = (color >> 4) & 0x3F;
            green = (greenScale * green) >> 7;
            blue = (color >> 9) & 0x3F;
            blue = (blueScale * blue) >> 7;
            LIMIT_COLOR(blue);
            LIMIT_COLOR(green);
            LIMIT_COLOR(red);
            g_FieldPaletteBuffer[dst][i] = (blue << 10) | (green << 5) | red | (color & COLOR_STP);
            if (!g_FieldPaletteBuffer[dst][i]) {
                g_FieldPaletteBuffer[dst][i] = COLOR_STP;
            }
        }
    }
    PC_INC(11);
    return 0;
}

// Party membership and field models

static void SetPcModel(void) {
    if (FIELD_PARTY(0) != CHAR_EMPTY && g_CharIdToEntity[FIELD_PARTY(0)] != NO_ENTITY &&
        g_EntityToModel[g_CharIdToEntity[FIELD_PARTY(0)]] != NO_MODEL) {
        g_FieldStatePtr->pcModelId = g_EntityToModel[g_CharIdToEntity[FIELD_PARTY(0)]];
    }
}

s32 OpcodeFuncPc(void) {
    u8 charId;
    s32 i;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("pc", 1);
    }

    charId = GET_PARAM_U8(1);
    g_CharIdToEntity[charId] = g_CurrentEntity;

    for (i = 0; i < NUM_PARTY; i++) {
        if (FIELD_PARTY(i) == charId) {
            if (i != 0) {
                THIS_MODEL.visible = 0;
                THIS_MODEL.solidOff = 1;
                THIS_MODEL.talkOff = 1;
            } else {
                g_FieldStatePtr->pcModelId = THIS_MODEL_ID;
            }

            PC_INC(2);
            return 0;
        }
    }

    g_CharIdToEntity[charId] = g_CurrentEntity;

    THIS_MODEL.visible = 0;
    THIS_MODEL.solidOff = 1;
    THIS_MODEL.talkOff = 1;

    PC_INC(2);
    return 0;
}

s32 OpcodeFuncPrtyp(void) {
    s32 i;
    u8 charId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("prtyp", 1);
    }

    charId = GET_PARAM_U8(1);
    for (i = 0; i < NUM_PARTY; i++) {
        if (FIELD_PARTY(i) == charId) {
            PC_INC(2);
            SetPcModel();
            PartyFromBank2ToSave(0);
            return 0;
        }
    }

    for (i = 0; i < NUM_PARTY; i++) {
        if (FIELD_PARTY(i) == CHAR_EMPTY) {
            ADD_PARTY_MEMBER(i, charId);

            if (g_DebugLevel & DEBUG_ANY) {
                FieldDebugPrintValue("p+ ef=", g_CharIdToEntity[charId], 2);
            }
            PC_INC(2);
            SetPcModel();
            PartyFromBank2ToSave(1);
            return 0;
        }
    }

    ADD_PARTY_MEMBER(2, charId);
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("p+ lf=", g_CharIdToEntity[charId], 2);
    }
    PC_INC(2);
    SetPcModel();
    PartyFromBank2ToSave(1);
    return 0;
}

s32 OpcodeFuncPrtym(void) {
    s32 i;
    u8 charId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("prtym", 1);
    }

    charId = GET_PARAM_U8(1);

    for (i = 0; i < NUM_PARTY; i++) {
        if (FIELD_PARTY(i) == charId) {
            FIELD_PARTY(i) = CHAR_EMPTY;
            PartyFromBank2ToSave(1);
            SetPcModel();
            PC_INC(2);
            return 0;
        }
    }

    PartyFromBank2ToSave(1);
    SetPcModel();
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncPrtye(void) {
    u8 newParty[NUM_PARTY];
    s32 i;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("prtye", 3);
    }

    for (i = 0; i < NUM_PARTY; i++) {
        newParty[i] = GET_PARAM_U8(1 + i);
    }

    PartyReplace(newParty);
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncSptye(void) {
    u8 newParty[NUM_PARTY];
    s32 i;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("sptye", 5);
    }

    for (i = 0; i < NUM_PARTY; i++) {
        newParty[i] = FieldEventReadMemoryU8(1 + i, 3 + i);
    }

    PartyReplace(newParty);
    PC_INC(6);
    return 0;
}

s32 OpcodeFuncGptye(void) {
    s32 i;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("gptye", 5);
    }

    for (i = 0; i < NUM_PARTY; i++) {
        FieldEventWriteMemoryU8(1 + i, 3 + i, FIELD_PARTY(i));
    }
    PC_INC(6);
    return 0;
}

// The party: the savemap has one, the scripts another one in bank 2 (FIELD_PARTY). These functions keep them the same.

// Partial replace of bank 2 party with newParty.
// Any free slots in newParty are taken up by members of bank 2 party.
// The result is then transferred to main party in save.
static void PartyReplace(u8* newParty) {
    s32 i, j;

    // Remove requested members from old party.
    for (i = 0; i < NUM_PARTY; i++) {
        if (newParty[i] != CHAR_EMPTY) {
            for (j = 0; j < NUM_PARTY; j++) {
                if (newParty[i] == FIELD_PARTY(j)) {
                    FIELD_PARTY(j) = CHAR_EMPTY;
                }
            }
        }
    }

    // Add remaining members of old party to empty slots in new party.
    for (i = 0; i < NUM_PARTY; i++) {
        if (FIELD_PARTY(i) != CHAR_EMPTY) {
            for (j = 0; j < NUM_PARTY; j++) {
                if (newParty[j] == CHAR_EMPTY) {
                    newParty[j] = FIELD_PARTY(i);
                    j = NUM_PARTY;
                }
            }
        }
    }

    // Overwrite old party with new party.
    for (i = 0; i < NUM_PARTY; i++) {
        // Convert forced empty slots to regular empty slots.
        if (newParty[i] == CHAR_FORCE_EMPTY) {
            newParty[i] = CHAR_EMPTY;
        }

        ADD_PARTY_MEMBER(i, newParty[i]);
    }

    PartyFromBank2ToSave(1);
    SetPcModel();
}

// Compares two sets of parties and returns which members don't exist in both.
static void PartyCompare(u8* party1, u8* party2, u8* party2Only, u8* party1Only) {
    s32 i, j, k;

    for (i = 0; i < NUM_PARTY; i++) {
        party2Only[i] = CHAR_EMPTY;
        party1Only[i] = CHAR_EMPTY;
    }

    k = 0;
    for (i = 0; i < NUM_PARTY; i++) {
        for (j = 0; j < NUM_PARTY; j++) {
            if (party2[i] == party1[j]) {
                goto foundInParty1; // a break and a test of j give other code, here and below
            }
        }
        party2Only[k++] = party2[i];
    foundInParty1:;
    }

    k = 0;
    for (i = 0; i < NUM_PARTY; i++) {
        for (j = 0; j < NUM_PARTY; j++) {
            if (party1[i] == party2[j]) {
                goto foundInParty2;
            }
        }
        party1Only[k++] = party1[i];
    foundInParty2:;
    }
}

// Transfers party from bank 2 to save while preserving order in save of
// characters existing in both parties. The parameter is not used.
static void PartyFromBank2ToSave(s32 changed) {
    u8 notInSave[NUM_PARTY];
    u8 notInBank2[NUM_PARTY];

    PartyCompare(Savemap.partyID, &FIELD_PARTY(0), notInSave, notInBank2);
    PartyRemove(Savemap.partyID, notInBank2);
    PartyAdd(Savemap.partyID, notInSave);
    g_PartyUpdatedByFieldScript = 1;
}

// Transfers party from save to bank 2 while preserving order in bank 2 of
// characters existing in both parties.
void PartyFromSaveToBank2(void) {
    u8 notInBank2[NUM_PARTY];
    u8 notInSave[NUM_PARTY];

    PartyCompare(&FIELD_PARTY(0), Savemap.partyID, notInBank2, notInSave);
    PartyRemove(&FIELD_PARTY(0), notInSave);
    PartyAdd(&FIELD_PARTY(0), notInBank2);
}

static void PartyRemove(u8* party, u8* toRemove) {
    s32 i, j;

    for (i = 0; i < NUM_PARTY; i++) {
        for (j = 0; j < NUM_PARTY; j++) {
            if (toRemove[i] == party[j]) {
                party[j] = CHAR_EMPTY;
            }
        }
    }
}

// Adds characters from toAdd to the first free slots in party.
static void PartyAdd(u8* party, u8* toAdd) {
    s32 i, j;

    for (i = 0; i < NUM_PARTY; i++) {
        for (j = 0; j < NUM_PARTY; j++) {
            if (party[j] == CHAR_EMPTY) {
                party[j] = toAdd[i];
                break;
            }
        }
    }
}

s32 OpcodeFuncPrtyq(void) {
    s32 i;
    u8 charId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("prtyq", 2);
    }

    charId = GET_PARAM_U8(1);

    for (i = 0; i < NUM_PARTY; i++) {
        if (FIELD_PARTY(i) == charId) {
            if (g_DebugLevel & DEBUG_ANY) {
                FieldDebugPrintValue("prty=TRUE", 0, 0);
            }
            PC_INC(3);
            return 0;
        }
    }

    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("prty=FALSE", 0, 0);
    }
    PC_INC(GET_PARAM_U8(2) + 2);
    return 0;
}

s32 OpcodeFuncMembq(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("membq", 2);
    }

    if ((1 << GET_PARAM_U8(1)) & Savemap.phs_visibility_mask) {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("memb=TRUE", 0, 0);
        }
        PC_INC(3);
        return 0;
    }

    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("memb=FALSE", 0, 0);
    }
    PC_INC(GET_PARAM_U8(2) + 2);
    return 0;
}

s32 OpcodeFuncMmbPlusMinus(void) {
    s16 i;
    s16 charId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mmb+-", 3);
    }

    charId = GET_PARAM_U8(2);

    if (GET_PARAM_U8(1)) {
        Savemap.phs_visibility_mask |= 1 << charId;
    } else {
        Savemap.phs_visibility_mask &= ~(1 << charId);
        // Unlike PRTYM this does not change the party of the savemap.
        for (i = 0; i < NUM_PARTY; i++) {
            if (FIELD_PARTY(i) == charId) {
                FIELD_PARTY(i) = CHAR_EMPTY;
            }
        }
    }

    PC_INC(3);
    return 0;
}

s32 OpcodeFuncMmblk(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mmblk", 3);
    }

    Savemap.phs_locking_mask |= 1 << GET_PARAM_U8(1);
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncMmbuk(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mmbuk", 3);
    }

    Savemap.phs_locking_mask &= ~(1 << GET_PARAM_U8(1));
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncSolid(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("solid", 1);
    }

    if (THIS_MODEL_ID != NO_MODEL) {
        THIS_MODEL.solidOff = GET_PARAM_U8(1);
    }
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncVwoft(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("vwoft", 6);
    }
    if (GET_PARAM_U8(6) == OMODE_INSTANT) {
        g_FieldStatePtr->viewOffset = FieldEventReadMemoryS16(1, 2);
        g_FieldStatePtr->viewOffsetNumSteps = 0;
        g_FieldStatePtr->viewOffsetCurrentStep = 0;
        g_FieldStatePtr->viewOffsetMode = OMODE_INSTANT;
        g_FieldStatePtr->viewOffsetStart = 0;
        g_FieldStatePtr->viewOffsetTarget = 0;
        PC_INC(7);
        return 0;
    }
    g_FieldStatePtr->viewOffsetStart = g_FieldStatePtr->viewOffset;
    g_FieldStatePtr->viewOffsetTarget = FieldEventReadMemoryS16(1, 2);
    g_FieldStatePtr->viewOffsetNumSteps = FieldEventReadMemoryS16(2, 4);
    g_FieldStatePtr->viewOffsetMode = GET_PARAM_U8(6);
    g_FieldStatePtr->viewOffsetCurrentStep = 0;
    PC_INC(7);
    return 0;
}

// Joining and splitting the party

s32 OpcodeFuncJoin(void) {
    s16 i;
    s16 partyChar2, partyChar3;
    s16 done2, done3;
    s16 charId;
    s16 pcEntity;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("join", 1);
    }
    g_EntityForSplitJoin = g_CurrentEntity;
    partyChar2 = FIELD_PARTY(1);
    if (partyChar2 != CHAR_EMPTY) {
        done2 = FieldEventJoinUpdate(g_CharIdToEntity[partyChar2], GET_PARAM_U8(1));
    } else {
        done2 = 1;
    }
    partyChar3 = FIELD_PARTY(2);
    if (partyChar3 != CHAR_EMPTY) {
        done3 = FieldEventJoinUpdate(g_CharIdToEntity[partyChar3], GET_PARAM_U8(1));
    } else {
        done3 = 1;
    }

    if (done2 && done3) {
        for (i = 0; i < NUM_PARTY; i++) {
            charId = FIELD_PARTY(i);
            if (charId == CHAR_EMPTY) {
                continue;
            }
            // Bug: NO_ENTITY is not tested, it writes behind the end of the table.
            g_EntitySplitJoinState[g_CharIdToEntity[charId]] = SPLIT_JOIN_NONE;
            if (i == 0 && g_CharIdToEntity[charId] != NO_ENTITY) {
                g_FieldEntityPtr[g_EntityToModel[g_CharIdToEntity[charId]]].solidOff = 0;
            }
        }
        g_FieldStatePtr->characterLock = g_CharacterLock;
        g_EntityForSplitJoin = NO_ENTITY;
        PC_INC(2);
        return 0;
    }

    g_FieldStatePtr->characterLock = 1;
    if (FIELD_PARTY(0) != CHAR_EMPTY) {
        pcEntity = g_CharIdToEntity[FIELD_PARTY(0)];
        if (pcEntity != NO_ENTITY) {
            g_EntitySplitJoinState[pcEntity] = SPLIT_JOIN_MOVE;
            ENTITY_MODEL(pcEntity).scriptedMoveMode = SMODE_NONE;
            ENTITY_MODEL(pcEntity).actionState = ACTION_START;
            ENTITY_MODEL(pcEntity).solidOff = 1;
        }
    }
    return 1;
}

s32 OpcodeFuncSplit(void) {
    s16 i;
    s16 partyChar2, partyChar3; // later: this member is done. Variables of their own, as in JOIN, give other registers
    s16 charId;
    s16 pcEntity;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("split", 8);
    }
    g_EntityForSplitJoin = g_CurrentEntity;
    partyChar2 = FIELD_PARTY(1);
    if (partyChar2 == CHAR_EMPTY) {
        partyChar2 = 1;
    } else {
        partyChar2 =
            FieldEventSplitUpdate(g_CharIdToEntity[partyChar2], FieldEventReadMemoryS16(1, 4),
                                  FieldEventReadMemoryS16(2, 6), FieldEventReadMemoryU8(3, 8), GET_PARAM_U8(14));
    }
    partyChar3 = FIELD_PARTY(2);
    if (partyChar3 == CHAR_EMPTY) {
        partyChar3 = 1;
    } else {
        partyChar3 =
            FieldEventSplitUpdate(g_CharIdToEntity[partyChar3], FieldEventReadMemoryS16(4, 9),
                                  FieldEventReadMemoryS16(5, 11), FieldEventReadMemoryU8(6, 13), GET_PARAM_U8(14));
    }

    // From here on as in JOIN, except for the size of the opcode
    if (partyChar2 && partyChar3) {
        for (i = 0; i < NUM_PARTY; i++) {
            charId = FIELD_PARTY(i);
            if (charId == CHAR_EMPTY) {
                continue;
            }
            g_EntitySplitJoinState[g_CharIdToEntity[charId]] = SPLIT_JOIN_NONE;
            if (i == 0 && g_CharIdToEntity[charId] != NO_ENTITY) {
                g_FieldEntityPtr[g_EntityToModel[g_CharIdToEntity[charId]]].solidOff = 0;
            }
        }
        g_FieldStatePtr->characterLock = g_CharacterLock;
        g_EntityForSplitJoin = NO_ENTITY;
        PC_INC(15);
        return 0;
    }

    g_FieldStatePtr->characterLock = 1;
    if (FIELD_PARTY(0) != CHAR_EMPTY) {
        pcEntity = g_CharIdToEntity[FIELD_PARTY(0)];
        if (pcEntity != NO_ENTITY) {
            g_EntitySplitJoinState[pcEntity] = SPLIT_JOIN_MOVE;
            ENTITY_MODEL(pcEntity).scriptedMoveMode = SMODE_NONE;
            ENTITY_MODEL(pcEntity).actionState = ACTION_START;
            ENTITY_MODEL(pcEntity).solidOff = 1;
        }
    }
    return 1;
}

static s32 FieldEventJoinUpdate(s16 entityId, s16 numSteps) {
    VECTOR start, target;
    s32 distance;
    s16 pcEntity;

    if (FIELD_PARTY(0) == CHAR_EMPTY) {
        return 1;
    }
    pcEntity = g_CharIdToEntity[FIELD_PARTY(0)];
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("join p0=", pcEntity, 2);
    }
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("join p1=", entityId, 2);
    }
    if (pcEntity == NO_ENTITY || entityId == NO_ENTITY) {
        return 1;
    }

    switch (g_EntitySplitJoinState[entityId]) {
    case SPLIT_JOIN_NONE:
        start.vx = FROM_FIXED(ENTITY_MODEL(entityId).posX);
        start.vy = FROM_FIXED(ENTITY_MODEL(entityId).posY);
        start.vz = FROM_FIXED(ENTITY_MODEL(entityId).posZ);
        target.vx = FROM_FIXED(ENTITY_MODEL(pcEntity).posX);
        target.vy = FROM_FIXED(ENTITY_MODEL(pcEntity).posY);
        target.vz = FROM_FIXED(ENTITY_MODEL(pcEntity).posZ);
        FieldEventSplitJoinSetTurn(entityId, ENTITY_MODEL(entityId).dir,
                                   FieldEntityDirByVec(&start, &target, &distance));
        g_EntitySplitJoinState[entityId] = SPLIT_JOIN_TURN;
        break;
    case SPLIT_JOIN_MOVE:
        if (FieldEventSplitJoinEndMove(entityId)) {
            ENTITY_MODEL(entityId).solidOff = 1;
            ENTITY_MODEL(entityId).talkOff = 1;
            ENTITY_MODEL(entityId).visible = 0;
            g_EntitySplitJoinState[entityId] = SPLIT_JOIN_DONE;
            return 1;
        }
        break;
    case SPLIT_JOIN_TURN:
        if (FieldEventSplitJoinEndTurn(entityId)) {
            FieldEventSplitJoinSetMove(entityId, FROM_FIXED(ENTITY_MODEL(pcEntity).posX),
                                       FROM_FIXED(ENTITY_MODEL(pcEntity).posY), numSteps, 0);
            g_EntitySplitJoinState[entityId] = SPLIT_JOIN_MOVE;
            if (g_DebugLevel & DEBUG_ANY) {
                FieldDebugPrintValue("end setmove", 0, 0);
            }
        }
        break;
    case SPLIT_JOIN_DONE:
        return 1;
    }
    return 0;
}

static s32 FieldEventSplitUpdate(s16 entityId, s16 x, s16 y, u8 direction, s16 numSteps) {
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("split p1=", entityId, 2);
    }
    if (entityId == NO_ENTITY) {
        return 1;
    }

    switch (g_EntitySplitJoinState[entityId]) {
    case SPLIT_JOIN_NONE:
        FieldEventSplitJoinSetMove(entityId, x, y, numSteps, 1);
        g_EntitySplitJoinState[entityId] = SPLIT_JOIN_MOVE;
        break;
    case SPLIT_JOIN_MOVE:
        if (FieldEventSplitJoinEndMove(entityId)) {
            ENTITY_MODEL(entityId).solidOff = 0;
            ENTITY_MODEL(entityId).talkOff = 0;
            FieldEventSplitJoinSetTurn(entityId, ENTITY_MODEL(entityId).dir, direction);
            g_EntitySplitJoinState[entityId] = SPLIT_JOIN_TURN;
        }
        break;
    case SPLIT_JOIN_TURN:
        if (FieldEventSplitJoinEndTurn(entityId)) {
            g_EntitySplitJoinState[entityId] = SPLIT_JOIN_DONE;
            return 1;
        }
        break;
    case SPLIT_JOIN_DONE:
        return 1;
    }
    return 0;
}

static void FieldEventSplitJoinSetMove(s16 entityId, s16 x, s16 y, s16 numSteps, s16 copyPcPos) {
    VECTOR start, target;
    s32 distance;
    FieldModel* model;
    s32 entryId;
    FieldModelAnimation* anims;
    s16 pcEntity;

    if (FIELD_PARTY(0) == CHAR_EMPTY) {
        return;
    }
    pcEntity = g_CharIdToEntity[FIELD_PARTY(0)];
    if (pcEntity == NO_ENTITY) {
        return;
    }

    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("set move x=", x, 4);
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("set move y=", y, 4);
        }
    }
    ENTITY_MODEL(entityId).visible = 1;
    ENTITY_MODEL(entityId).solidOff = 1;
    ENTITY_MODEL(entityId).talkOff = 1;
    if (copyPcPos) {
        ENTITY_MODEL(entityId).posX = ENTITY_MODEL(pcEntity).posX;
        ENTITY_MODEL(entityId).posY = ENTITY_MODEL(pcEntity).posY;
        ENTITY_MODEL(entityId).posZ = ENTITY_MODEL(pcEntity).posZ;
        ENTITY_MODEL(entityId).posI = ENTITY_MODEL(pcEntity).posI;
    }
    ENTITY_MODEL(entityId).actionArg = 0;
    ENTITY_MODEL(entityId).dirLock = 0;
    ENTITY_MODEL(entityId).moveEndX = TO_FIXED(x);
    ENTITY_MODEL(entityId).moveEndY = TO_FIXED(y);
    g_SplitJoinOrigMoveSpeed[g_EntityToModel[entityId]] = ENTITY_MODEL(entityId).moveSpeed;
    start.vx = FROM_FIXED(ENTITY_MODEL(entityId).posX);
    start.vy = FROM_FIXED(ENTITY_MODEL(entityId).posY);
    start.vz = FROM_FIXED(ENTITY_MODEL(entityId).posZ);
    target.vx = x;
    target.vy = y;
    target.vz = FROM_FIXED(ENTITY_MODEL(entityId).posZ);
    FieldEntityDirByVec(&start, &target, &distance);

    ENTITY_MODEL(entityId).moveSpeed = (distance << 8) / numSteps;
    if (ENTITY_MODEL(entityId).moveSpeed > FIELD_SCALE_ONE * 3) {
        if (ENTITY_MODEL(entityId).activeAnimId != ANIM_RUN) {
            START_ANIM(ENTITY_MODEL(entityId), g_EntityToModel[entityId], ANIM_RUN);
        }
    } else if (ENTITY_MODEL(entityId).activeAnimId != ANIM_WALK) {
        START_ANIM(ENTITY_MODEL(entityId), g_EntityToModel[entityId], ANIM_WALK);
    }
    g_FieldModelAnimStatus[g_EntityToModel[entityId]] = ANIMSTATUS_SCRIPTED_LOOP;
    ENTITY_MODEL(entityId).scriptedMoveMode = SMODE_WALK;
    ENTITY_MODEL(entityId).actionState = ACTION_START;
}

static s32 FieldEventSplitJoinEndMove(s16 entityId) {
    if (ENTITY_MODEL(entityId).actionState != ACTION_DONE) {
        return 0;
    }
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("end move", 0, 0);
    }
    ENTITY_MODEL(entityId).scriptedMoveMode = SMODE_NONE;
    ENTITY_MODEL(entityId).actionState = ACTION_START;
    g_FieldModelAnimStatus[g_EntityToModel[entityId]] = ANIMSTATUS_DEFAULT_LOOP;
    ENTITY_MODEL(entityId).moveSpeed = g_SplitJoinOrigMoveSpeed[g_EntityToModel[entityId]];
    return 1;
}

static void FieldEventSplitJoinSetTurn(s16 entityId, u8 startDirection, u8 endDirection) {
    s16 start, end, diff;

    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("set turn=", endDirection, 2);
    }
    if (g_EntityToModel[entityId] == NO_MODEL) {
        return;
    }
    ENTITY_MODEL(entityId).turnStart = startDirection;
    ENTITY_MODEL(entityId).turnType = OMODE_SMOOTH;
    ENTITY_MODEL(entityId).turnStep = 0;
    ENTITY_MODEL(entityId).turnSteps = 16;
    ENTITY_MODEL(entityId).turnEnd = endDirection;
    end = ENTITY_MODEL(entityId).turnEnd;
    start = ENTITY_MODEL(entityId).turnStart;
    diff = end - start;
    if (diff < 0) {
        diff = ~diff + 1;
    }
    if (diff > FULL_TURN / 2) {
        if (end > start) {
            ENTITY_MODEL(entityId).turnEnd = end - FULL_TURN;
        } else {
            ENTITY_MODEL(entityId).turnEnd = end + FULL_TURN;
        }
    }
}

static s32 FieldEventSplitJoinEndTurn(s16 entityId) {
    if (g_EntityToModel[entityId] == NO_MODEL) {
        return 1;
    }
    if (ENTITY_MODEL(entityId).turnType == OMODE_DONE) {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("end turn", 0, 0);
        }
        ENTITY_MODEL(entityId).turnType = OMODE_INSTANT;
        ENTITY_MODEL(entityId).turnStep = 0;
        ENTITY_MODEL(entityId).turnSteps = 0;
        return 1;
    }
    return 0;
}

// Fades, walkmesh locks and screen effects

s32 OpcodeFuncFade(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("fade", 8);
    }
    g_FieldStatePtr->fadeType = GET_PARAM_U8(7);
    switch (g_FieldStatePtr->fadeType) {
    case FFT_INSTANT:
        break;
    case FFT_INV4_TO_FIELD_SUB:
    case FFT_STANDARD_TO_FIELD_ADD:
    case FFT_INSTANT_INV1_SUB_HOLD_FIELD:
    case FFT_INSTANT_STANDARD_ADD_HOLD_FIELD:
        g_FieldStatePtr->fadeAdjust = GET_PARAM_U8(8) + 1;
        break;
    case FFT_FIELD_TO_INV4_SUB:
    case FFT_FIELD_TO_STANDARD_ADD:
    case FFT_INSTANT_INV1_SUB_HOLD_COLOR:
    case FFT_INSTANT_STANDARD_ADD_HOLD_COLOR:
        g_FieldStatePtr->fadeAdjust = GET_PARAM_U8(8);
        break;
    }
    g_FieldStatePtr->fadeSpeed = GET_PARAM_U8(6);
    g_FieldStatePtr->fadeRed = FieldEventReadMemoryU8(1, 3);
    g_FieldStatePtr->fadeGreen = FieldEventReadMemoryU8(2, 4);
    g_FieldStatePtr->fadeBlue = FieldEventReadMemoryU8(4, 5);
    PC_INC(9);
    return 0;
}

s32 OpcodeFuncNfade(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("nfade", 8);
    }
    g_FieldStatePtr->fadeType = GET_PARAM_U8(3);
    g_FieldStatePtr->nFadeRedTarget = FieldEventReadMemoryU8(1, 4);
    g_FieldStatePtr->nFadeGreenTarget = FieldEventReadMemoryU8(2, 5);
    g_FieldStatePtr->nFadeBlueTarget = FieldEventReadMemoryU8(3, 6);
    g_FieldStatePtr->fadeAdjust = 0;
    g_FieldStatePtr->fadeSpeed = FieldEventReadMemoryS16(4, 7);
    PC_INC(9);
    return 0;
}

s32 OpcodeFuncFadew(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("fadew", 0);
    }
    switch (g_FieldStatePtr->fadeType) {
    case FFT_INSTANT:
    case FFT_INSTANT_BLACK:
        PC_INC(1);
        return 0;
    case FFT_INV4_TO_FIELD_SUB:
    case FFT_STANDARD_TO_FIELD_ADD:
    case FFT_INSTANT_INV1_SUB_HOLD_FIELD:
    case FFT_INSTANT_STANDARD_ADD_HOLD_FIELD:
        if (g_FieldStatePtr->fadeAdjust == 0) {
            PC_INC(1);
            return 0;
        }
        return 1;
    case FFT_FIELD_TO_INV4_SUB:
    case FFT_FIELD_TO_STANDARD_ADD:
    case FFT_INSTANT_INV1_SUB_HOLD_COLOR:
    case FFT_INSTANT_STANDARD_ADD_HOLD_COLOR:
        if (g_FieldStatePtr->fadeAdjust >= 255) {
            PC_INC(1);
            return 0;
        }
        return 1;
    }

    if (g_FieldStatePtr->fadeAdjust == g_FieldStatePtr->fadeSpeed) {
        PC_INC(1);
        return 0;
    }
    return 1;
}

s32 OpcodeFuncIdlck(void) {
    s16 triangleId;
    s16 byteIndex;
    s16 bitIndex;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("idlck", 3);
    }
    GET_PARAM_16(triangleId, 1);
    byteIndex = triangleId / 8;
    bitIndex = triangleId % 8;
    if (GET_PARAM_U8(3)) {
        g_FieldStatePtr->blockedAccesses[byteIndex] |= 1 << bitIndex;
    } else {
        g_FieldStatePtr->blockedAccesses[byteIndex] &= ~(1 << bitIndex);
    }
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncGwcol(void) {
    s16 color;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("gwcol", 6);
    }
    color = FieldEventReadMemoryU8(1, 3);
    color *= 3;
    FieldEventWriteMemoryU8(2, 4, g_MenuColors[color]);
    FieldEventWriteMemoryU8(3, 5, g_MenuColors[color + 1]);
    FieldEventWriteMemoryU8(4, 6, g_MenuColors[color + 2]);
    PC_INC(7);
    return 0;
}

s32 OpcodeFuncSwcol(void) {
    s16 color;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("swcol", 6);
    }
    color = FieldEventReadMemoryU8(1, 3);
    color *= 3;
    g_MenuColors[color] = FieldEventReadMemoryU8(2, 4);
    g_MenuColors[color + 1] = FieldEventReadMemoryU8(3, 5);
    g_MenuColors[color + 2] = FieldEventReadMemoryU8(4, 6);
    PC_INC(7);
    return 0;
}

s32 OpcodeFuncLstmp(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("lstmp", 2);
    }
    FieldEventWriteMemoryS16(2, 2, g_FieldStatePtr->prevFieldId);
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncShake(void) {
    u8 axisMask;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("shake", 7);
    }
    axisMask = GET_PARAM_U8(3);
    if (axisMask & SHAKE_X) {
        g_FieldStatePtr->shakeX.enabled = 1;
        g_FieldStatePtr->shakeX.amplitude = FieldEventReadMemoryU8(1, 4);
        g_FieldStatePtr->shakeX.numStepsPerSegment = FieldEventReadMemoryU8(2, 5);
    } else {
        g_FieldStatePtr->shakeX.enabled = 0;
    }
    if (axisMask & SHAKE_Y) {
        g_FieldStatePtr->shakeY.enabled = 1;
        g_FieldStatePtr->shakeY.amplitude = FieldEventReadMemoryU8(3, 6);
        g_FieldStatePtr->shakeY.numStepsPerSegment = FieldEventReadMemoryU8(4, 7);
    } else {
        g_FieldStatePtr->shakeY.enabled = 0;
    }
    PC_INC(8);
    return 0;
}

// Inventory and special commands

s32 OpcodeFuncStitm(void) {
    u16 item;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("stitm", 4);
    }
    item = INV_STACK(FieldEventReadMemoryU8(2, 4));
    item |= FieldEventReadMemoryS16(1, 2);
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("S item=", item, 4);
    }
    SysMenuAddItem(item);
    PC_INC(5);
    return 0;
}

s32 OpcodeFuncDlitm(void) {
    u16 item;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("dlitm", 4);
    }
    item = INV_STACK(FieldEventReadMemoryU8(2, 4));
    item |= FieldEventReadMemoryS16(1, 2);
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("G item=", item, 4);
    }
    SysMenuRemoveItem(item);
    PC_INC(5);
    return 0;
}

s32 OpcodeFuncCkitm(void) {
    u16 item;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("ckitm", 4);
    }
    item = SysMenuSearchItem(FieldEventReadMemoryS16(1, 2));
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("C item=", item, 4);
    }
    if (item == INV_EMPTY) {
        item = 0;
    }
    FieldEventWriteMemoryU8(2, 4, INV_COUNT(item));
    PC_INC(5);
    return 0;
}

// In JP International the debug-only operations still consume their operands but do no work.
s32 OpcodeFuncSpcal(void) {
    s32 i;
    u16 bankOffset;
    u16 nameLength;
    u8* name;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("spcal", 8);
    }

    switch (GET_PARAM_U8(1)) {
    case SPECIAL_CLEAR_ITEMS:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("clitm", 8);
        }
#ifndef NO_EVENT_DEBUGGER
        for (i = 0; i < DEBUG_ITEM_ID_COUNT; i++) {
            SysMenuRemoveItem(INV_ENTRY(MAX_INVENTORY_STACK, (u16)i));
        }
#endif
        PC_INC(2);
        return 0;
    case SPECIAL_RESET_GLOBALS:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("rsglb", 8);
        }
#ifndef NO_EVENT_DEBUGGER
        SysSavemapReset();
#endif
        PC_INC(2);
        return 0;
    case SPECIAL_SET_CHAR_NAME:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("spcnm", 8);
        }
        CopyDialogToCharName(GET_PARAM_U8(2), GET_PARAM_U8(3));
        PC_INC(4);
        return 0;
    case SPECIAL_MOVIE_LOCK:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("mvlck", 2);
        }
        g_MovieLock = GET_PARAM_U8(2);
        PC_INC(3);
        return 0;
    case SPECIAL_BATTLE_LOCK:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("btlck", 2);
        }
        g_BattleLock = GET_PARAM_U8(2);
        PC_INC(3);
        return 0;
    case SPECIAL_FILL_ITEMS:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("flitm", 8);
        }
#ifndef NO_EVENT_DEBUGGER
        for (i = 0; i < DEBUG_ITEM_ID_COUNT; i++) {
            SysMenuAddItem(INV_ENTRY(MAX_INVENTORY_STACK, (u16)i));
        }
#endif
        PC_INC(2);
        return 0;
    case SPECIAL_FILL_MATERIA:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("flmat", 8);
        }
#ifndef NO_EVENT_DEBUGGER
        for (i = 0; i < 80; i++) {
            SysMenuAddMateria(i);
        }
#endif
        PC_INC(2);
        return 0;
    case SPECIAL_SET_MSG_SPEED:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("smspd", 3);
        }
        Savemap.field_msg_speed = 255 - FieldEventReadMemoryU8(4, 3);
        PC_INC(4);
        return 0;
    case SPECIAL_GET_MSG_SPEED:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("gmspd", 3);
        }
        FieldEventWriteMemoryU8(4, 3, 255 - Savemap.field_msg_speed);
        PC_INC(4);
        return 0;
    case SPECIAL_GET_CHAR_NAME:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("pname", 8);
        }
        // Bug: byte 4, the address in the bank, is not read; the name goes to the start of the bank.
        name = GetCharacterName(FieldEventReadMemoryU8(3, 3));
        nameLength = GET_PARAM_U8(5);
        bankOffset = 0;
        switch (GET_PARAM_U8(2) & 0xF) {
        case BANK5_8:
            bankOffset += SAVE_BANK_SIZE;
        case BANK4_8:
            bankOffset += SAVE_BANK_SIZE;
        case BANK3_8:
            bankOffset += SAVE_BANK_SIZE;
        case BANK2_8:
            bankOffset += SAVE_BANK_SIZE;
        }
        for (i = 0; i < nameLength; i++) {
            Savemap.memory_bank_1[bankOffset + i] = *name++;
        }
        Savemap.memory_bank_1[bankOffset + i] = TEXT_END;
        PC_INC(6);
        return 0;
    case SPECIAL_ARROW:
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("arrow", 8);
        }
        g_PosCursorDisabled = GET_PARAM_U8(2);
        PC_INC(3);
        return 0;
    }

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("?????", 8);
    }
    PC_INC(2);
    return 0;
}

// Background scrolling and depth

s32 OpcodeFuncBgscr(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("bgscr", 8);
    }
    switch (GET_PARAM_U8(2)) {
    case 2:
        g_FieldStatePtr->layer2ScrollXSpeed = FieldEventReadMemoryS16(1, 3);
        g_FieldStatePtr->layer2ScrollYSpeed = FieldEventReadMemoryS16(2, 5);
        break;
    case 3:
        g_FieldStatePtr->layer3ScrollXSpeed = FieldEventReadMemoryS16(1, 3);
        g_FieldStatePtr->layer3ScrollYSpeed = FieldEventReadMemoryS16(2, 5);
        break;
    default:
        break;
    }

    PC_INC(7);
    return 0;
}

s32 OpcodeFuncBgdph(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("bgdph", 8);
    }
    switch (GET_PARAM_U8(2)) {
    case 2:
        g_FieldStatePtr->layer2Depth = FieldEventReadMemoryS16(1, 3);
        break;
    case 3:
        g_FieldStatePtr->layer3Depth = FieldEventReadMemoryS16(1, 3);
        break;
    default:
        break;
    }

    PC_INC(5);
    return 0;
}

// Materia and menus

s32 OpcodeFuncSmtra(void) {
    s32 materia;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("smtra", 6);
    }
    materia = FieldEventReadMemoryU8(1, 3);
    materia |= FieldEventReadMemoryU8(2, 4) << 8;
    materia |= FieldEventReadMemoryU8(3, 5) << 16;
    materia |= FieldEventReadMemoryU8(4, 6) << 24;
    if (SysMenuAddMateria(materia) == -1) {
        Savemap.memory_bank_4[MATERIA_NO_ROOM] = 0;
    } else {
        Savemap.memory_bank_4[MATERIA_NO_ROOM] = 1;
    }
    PC_INC(7);
    return 0;
}

s32 OpcodeFuncDmtra(void) {
    s32 materia;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("dmtra", 7);
    }
    materia = FieldEventReadMemoryU8(1, 3);
    materia |= FieldEventReadMemoryU8(2, 4) << 8;
    materia |= FieldEventReadMemoryU8(3, 5) << 16;
    materia |= FieldEventReadMemoryU8(4, 6) << 24;
    SysMenuRemoveMateria(materia, GET_PARAM_U8(7));
    PC_INC(8);
    return 0;
}

s32 OpcodeFuncCmtra(void) {
    s32 materia;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("cmtra", 8);
    }
    materia = FieldEventReadMemoryU8(1, 4);
    materia |= FieldEventReadMemoryU8(2, 5) << 8;
    materia |= FieldEventReadMemoryU8(3, 6) << 16;
    materia |= FieldEventReadMemoryU8(4, 7) << 24;
    // SysMenuSearchMateria is empty, so the result is undefined.
    FieldEventWriteMemoryU8(6, 9, SysMenuSearchMateria(materia, GET_PARAM_U8(8)));
    PC_INC(10);
    return 0;
}

s32 OpcodeFuncMenu(void) {
    s32 wait;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("menu", 3);
    }
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("evt cmd=", g_FieldStatePtr->eventCmd, 2);
    }

    wait = 1; // the script stays here until the menu is closed. The code of JP_INT needs the variable.
    if (g_FieldStatePtr->eventCmd == EVTCMD_NONE) {
        g_FieldStatePtr->eventCmd = GET_PARAM_U8(2);
        g_FieldStatePtr->eventCmdParam = FieldEventReadMemoryU8(2, 3);
        g_FieldStatePtr->eventCmdState = EVTCMDST_IDLE;
        g_FieldEventReinit = 1;
        if (g_FieldStatePtr->eventCmd == EVTCMD_PARTY_MENU && g_FieldStatePtr->eventCmdParam == 0) {
            PC_INC(4);
        }
        return wait;
    }

    if (g_FieldStatePtr->eventCmd == GET_PARAM_U8(2)) {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("evt result=", g_FieldStatePtr->eventCmdState, 1);
        }
        if (g_FieldStatePtr->eventCmdState == EVTCMDST_DONE) {
            PC_INC(4);
            g_FieldStatePtr->eventCmd = EVTCMD_NONE;
            g_FieldStatePtr->eventCmdState = EVTCMDST_IDLE;
            PartyFromSaveToBank2();
            return 0;
        }
    } else if (GET_PARAM_U8(2) == EVTCMD_ABORT_MOVIE && g_FieldStatePtr->eventCmd == EVTCMD_PLAY_MOVIE) {
        g_FieldStatePtr->eventCmd = GET_PARAM_U8(2);
        g_FieldStatePtr->eventCmdState = EVTCMDST_IDLE;
    }
    return wait;
}

s32 OpcodeFuncMenu2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("menu", 1);
    }
    g_FieldStatePtr->menuDisabled = GET_PARAM_U8(1);
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncGetpc(void) {
    s32 partyId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("getpc", 3);
    }
    partyId = GET_PARAM_U8(2);
    if (partyId < NUM_PARTY) {
        FieldEventWriteMemoryU8(2, 3, Savemap.partyID[partyId]);
    }
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncMpara(void) {
    s32 window;
    s32 id;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mpara", 4);
    }
    window = GET_PARAM_U8(2);
    id = FieldEventReadMemoryU8(1, 3);
    g_WindowReplaceBank[window][id] = GET_PARAM_U8(1) & 0xF;
    g_WindowReplaceBankAddr[window][id] = GET_PARAM_U8(4);
    PC_INC(5);
    return 0;
}

s32 OpcodeFuncMpra2(void) {
    s32 window;
    s32 id;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mpra2", 5);
    }
    window = GET_PARAM_U8(2);
    id = FieldEventReadMemoryU8(1, 3);
    g_WindowReplaceBank[window][id] = GET_PARAM_U8(1) & 0xF;
    GET_PARAM_16(g_WindowReplaceBankAddr[window][id], 4);
    PC_INC(6);
    return 0;
}

// Fixed-point trigonometry

// Two bytes select the four banks. Then come three 16-bit operands and the destination address.

// 0xD4  SIN stores (rsin(angle) * factor + addend) >> 12. One full turn is 4096 angle units.
s32 OpcodeFuncSin(void) {
    s32 result;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("sin", 8);
    }

    result = rsin(FieldEventReadMemoryS16(1, 3));
    result *= FieldEventReadMemoryS16(2, 5);
    result += FieldEventReadMemoryS16(3, 7);

    FieldEventWriteMemoryS16(4, 9, result >> 12);

    PC_INC(10);
    return 0;
}

// 0xD5  COS uses the same fixed-point formula with rcos.
s32 OpcodeFuncCos(void) {
    s32 result;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("cos", 8);
    }

    result = rcos(FieldEventReadMemoryS16(1, 3));
    result *= FieldEventReadMemoryS16(2, 5);
    result += FieldEventReadMemoryS16(3, 7);

    FieldEventWriteMemoryS16(4, 9, result >> 12);

    PC_INC(10);
    return 0;
}

// Party recovery, HP, MP and gil

static void SystemRefreshParty(void) {
    s16 i;

    for (i = 0; i < NUM_PARTY; i++) {
        if (Savemap.partyID[i] != CHAR_EMPTY) {
            SysInitPlayerStatFromEquip(i);
            SysInitPlayerStatFromMateria(i);
        }
    }
    SysCalcTotalLureGilPreempVal();
}

static void SystemRestoreParty(void) {
    s32 i;

    SystemRefreshParty();
    for (i = 0; i < NUM_PARTY; i++) {
        SystemMenuAddHpByPartyId(i, FULL_HEAL);
        SystemMenuAddMpByPartyId(i, FULL_HEAL);
        if (Savemap.partyID[i] != CHAR_EMPTY && g_BattleCharIdToCharId[Savemap.partyID[i]] < NUM_CHARACTERS) {
            Savemap.party[g_BattleCharIdToCharId[Savemap.partyID[i]]].status_flags = 0;
        }
    }
}

s32 OpcodeFuncMhmmx(void) {
    u8 party[NUM_PARTY];
    s32 i;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mhmmx", 0);
    }
    for (i = 0; i < NUM_PARTY; i++) {
        party[i] = Savemap.partyID[i];
    }
    for (i = 0; i < NUM_PARTY; i++) {
        Savemap.partyID[i] = i;
    }
    SystemRestoreParty();
    for (i = 0; i < NUM_PARTY; i++) {
        Savemap.partyID[i] = i + 3;
    }
    SystemRestoreParty();
    for (i = 0; i < NUM_PARTY; i++) {
        Savemap.partyID[i] = i + 6;
    }
    SystemRestoreParty();
    for (i = 0; i < NUM_PARTY; i++) {
        Savemap.partyID[i] = party[i];
    }
    SystemRestoreParty();
    PC_INC(1);
    return 0;
}

s32 OpcodeFuncHmpmx(void) {
    s32 i;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("hmpmx", 0);
    }
    SystemRefreshParty();
    for (i = 0; i < NUM_PARTY; i++) {
        SystemMenuAddHpByPartyId(i, FULL_HEAL);
        SystemMenuAddMpByPartyId(i, FULL_HEAL);
    }
    PC_INC(1);
    return 0;
}

// Changes the HP or MP of a member of the party of the field, if it is in the party of the savemap too.
// After the second assignment "partyId" is the character: a second variable gives other registers.
#define CHANGE_POINTS(function)                                                                                        \
    SystemRefreshParty();                                                                                              \
    partyId = GET_PARAM_U8(2);                                                                                         \
    if (FIELD_PARTY(partyId) != CHAR_EMPTY) {                                                                          \
        partyId = FIELD_PARTY(partyId);                                                                                \
        for (i = 0; i < NUM_PARTY; i++) {                                                                              \
            if (Savemap.partyID[i] == partyId) {                                                                       \
                function(i, FieldEventReadMemoryS16(2, 3));                                                            \
            }                                                                                                          \
        }                                                                                                              \
    }

s32 OpcodeFuncMpPlus(void) {
    s32 partyId;
    s32 i;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mp+", 4);
    }
    CHANGE_POINTS(SystemMenuAddMpByPartyId);
    PC_INC(5);
    return 0;
}

s32 OpcodeFuncMpMinus(void) {
    s32 partyId;
    s32 i;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mp-", 4);
    }
    CHANGE_POINTS(SystemMenuRemoveMpByPartyId);
    PC_INC(5);
    return 0;
}

s32 OpcodeFuncHpPlus(void) {
    s32 partyId;
    s32 i;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("hp+", 4);
    }
    CHANGE_POINTS(SystemMenuAddHpByPartyId);
    PC_INC(5);
    return 0;
}

s32 OpcodeFuncHpMinus(void) {
    s32 partyId;
    s32 i;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("hp-", 4);
    }
    CHANGE_POINTS(SystemMenuRemoveHpByPartyId);
    PC_INC(5);
    return 0;
}

// 0x39  GOLD+ adds gil up to 0xFFFFFFFF. The high and low bank selectors address the low and high halves.
s32 OpcodeFuncGoldPlus(void) {
    u32 gold;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("gold+", 5);
    }
    gold = (u16)FieldEventReadMemoryS16(1, 2);
    gold |= (u16)FieldEventReadMemoryS16(2, 4) << 16;
    SystemMenuAddPartyGold(gold);
    PC_INC(6);
    return 0;
}

// 0x3A  GOLD- subtracts gil down to zero, with the same operands as GOLD+.
s32 OpcodeFuncGoldMinus(void) {
    u32 gold;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("gold-", 5);
    }
    gold = (u16)FieldEventReadMemoryS16(1, 2);
    gold |= (u16)FieldEventReadMemoryS16(2, 4) << 16;
    SystemMenuRemovePartyGold(gold);
    PC_INC(6);
    return 0;
}

// 0x3B  CHGLD stores gil at two addresses, low half first.
s32 OpcodeFuncChgld(void) {
    u32 partyGold;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("chgld", 3);
    }
    partyGold = SystemMenuGetPartyGold();
    FieldEventWriteMemoryS16(1, 2, partyGold);
    FieldEventWriteMemoryS16(2, 3, partyGold >> 16);
    PC_INC(4);
    return 0;
}

// Audio status, countdown and window values

s32 OpcodeFuncChmph(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("chmph", 3);
    }
    FieldEventWriteMemoryS16(1, 2, g_AkaoBgmLanes->measureNumber);
    FieldEventWriteMemoryU8(2, 3, g_AkaoBgmLanes->beatCur);
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncChmst(void) {
    u8 mask;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("chmst", 2);
    }
    mask = g_AkaoBgmLanes->activeMask != 0; // CHMST_MUSIC
    if (g_AkaoSfxLanes->activeMask) {
        mask |= CHMST_SOUND;
    }
    FieldEventWriteMemoryU8(2, 2, mask);
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncSttim(void) {
    s32 time;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("sttim", 5);
    }

    time = FieldEventReadMemoryU8(1, 3) * 60 * 60;
    time += FieldEventReadMemoryU8(2, 4) * 60;
    time += FieldEventReadMemoryU8(4, 5);
    Savemap.countdown_timer_seconds = time;

    PC_INC(6);
    return 0;
}

s32 OpcodeFuncWspcl(void) {
    u8 window;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wspcl", 5);
    }

    window = GET_PARAM_U8(1);
    g_WindowData[window].numDisplayType = GET_PARAM_U8(2);
    g_WindowData[window].numDisplayX = GET_PARAM_U8(3);
    g_WindowData[window].numDisplayY = GET_PARAM_U8(4);

    PC_INC(5);
    return 0;
}

s32 OpcodeFuncWnumb(void) {
    u8 window;
    s32 value;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wnumb", 7);
    }

    window = GET_PARAM_U8(2);
    // Bug: without a cast to u16 a low half from 0x8000 on sets all bits of the high half.
    value = FieldEventReadMemoryS16(1, 3);
    value |= FieldEventReadMemoryS16(2, 5) << 16;
    g_WindowData[window].numDisplayValue = value;
    g_WindowData[window].numDisplayLength = GET_PARAM_U8(7);

    PC_INC(8);
    return 0;
}

// Battle parameters and results

s32 OpcodeFuncBtlmd(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("btlmd", 2);
    }

    g_FieldStatePtr->battleParamsMode = GET_PARAM_U8(1);
    g_FieldStatePtr->defeatAllowed = GET_PARAM_U8(2);

    PC_INC(3);
    return 0;
}

s32 OpcodeFuncBtmd2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("btmd2", 2);
    }

    GET_PARAM_16(g_FieldStatePtr->battleParamsMode, 1);
    GET_PARAM_16(g_FieldStatePtr->defeatAllowed, 3); // the high byte is lost: the field has only 8 bits

    PC_INC(5);
    return 0;
}

s32 OpcodeFuncBtrlt(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("btrlt", 2);
    }

    FieldEventWriteMemoryS16(2, 2, g_BattleParams.mode);

    PC_INC(3);
    return 0;
}

s32 OpcodeFuncBtltb(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("btltb", 1);
    }

    g_FieldStatePtr->encounterTableId = GET_PARAM_U8(1);

    PC_INC(2);
    return 0;
}

// Model effects

s32 OpcodeFuncBlink(void) {
    u8 modelId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("blink", 8);
    }

    modelId = THIS_MODEL_ID;
    if (modelId != NO_MODEL) {
        g_FieldEntityPtr[modelId].blinkOff = GET_PARAM_U8(1);
    }

    PC_INC(2);
    return 0;
}

s32 OpcodeFuncKawai(void) {
    u16 size;
    u8 modelId;
    u8 kawaiType;
    u8 type;
    u8* params;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("kawai", 8);
    }

    size = GET_PARAM_U8(1);
    modelId = THIS_MODEL_ID;
    if (modelId != NO_MODEL) {
        kawaiType = GET_PARAM_U8(2);
        g_FieldModelData->models[g_FieldModelLoaderData[modelId].modelEntryIndex].kawaiType = kawaiType;
        THIS_MODEL.kawaiState = KAWAI_REQUESTED;
        type = kawaiType;
        THIS_MODEL.kawaiOp0 = 0;
        THIS_MODEL.kawaiParams = &GET_PARAM_U8(3);
    }

    // Bug: without a model type is not set and THIS_MODEL is not a model.
    if (type == KAWAI_EYES_MOUTH) {
        params = THIS_MODEL.kawaiParams;
        if (params[0] == 1 && params[1] == params[0] && params[2] == 0) {
            THIS_MODEL.blinkOff = 0;
            THIS_MODEL.blinkTimer = 0;
        } else {
            THIS_MODEL.blinkOff = 1;
        }
    }

    PC_INC(size);
    return 0;
}

s32 OpcodeFuncKawiw(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("kawiw", 0);
    }

    if (THIS_MODEL_ID != NO_MODEL) {
        if (THIS_MODEL.kawaiState != KAWAI_REQUESTED) {
            THIS_MODEL.kawaiState = KAWAI_IDLE;
            PC_INC(1);
            return 0;
        }
        return 1;
    }

    PC_INC(1);
    return 0;
}
