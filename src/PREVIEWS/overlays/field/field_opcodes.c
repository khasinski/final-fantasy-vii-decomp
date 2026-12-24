//! PSYQ=3.3 CC1=2.6.3 COMM=true

#include <game.h>
#include <libetc.h>
#include "field/field_private.h"
#include <field/field_opcodes.h>

#define GET_PARAM_U8(offset) (*((u8*)g_FieldScripts + g_FieldScriptPC[g_CurrentEntity] + (offset)))
// Two statements, so only between braces. The value may be signed or not.
#define GET_PARAM_16(value, offset)                                                                                    \
    value = GET_PARAM_U8(offset);                                                                                      \
    value |= (GET_PARAM_U8((offset) + 1) << 8)
#define PARAM_16(offset) (GET_PARAM_U8(offset) | (GET_PARAM_U8((offset) + 1) << 8))

// The model of an entity.
#define THIS_MODEL_ID g_EntityToModel[g_CurrentEntity]
#define ENTITY_MODEL(entity) g_pFieldEntity[g_EntityToModel[entity]]
#define THIS_MODEL ENTITY_MODEL(g_CurrentEntity)

#define PC_INC(x) (g_FieldScriptPC[g_CurrentEntity] += (x))
#define PC_DEC(x) (g_FieldScriptPC[g_CurrentEntity] -= (x))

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

// How FieldEventRequest waits for the script of the other entity.
enum { REQUEST_NO_WAIT = 1, REQUEST_WAIT_START, REQUEST_WAIT_END };

// Direction parameter of the turn opcodes.
enum { TURN_RIGHT, TURN_LEFT, TURN_SHORTEST };

// Opcodes that share a function with the one that waits for the animation.
#define OPCODE_ANIME2 0xAE
#define OPCODE_ANIM_EX2 0xAF
#define OPCODE_CANIM2 0xB0
#define OPCODE_CANM_EX2 0xB1

// In the high byte of the keys of KEY!, KEYON and KEYOF: the keys as the player has set them, not the buttons
#define KEY_MAPPED 2

#define PALETTE_VRAM_Y 480 // the palettes of the map
#define COLOR_STP 0x8000

// Axes of SHAKE and channels of CHMST
enum { SHAKE_X = 1, SHAKE_Y = 2 };
enum { CHMST_MUSIC = 1, CHMST_SOUND = 2 };

// Kinds of LADER. On the flipped ones the keys are exchanged.
enum { LADDER_VERTICAL, LADDER_VERTICAL_FLIPPED, LADDER_HORIZONTAL, LADDER_HORIZONTAL_FLIPPED };

// First parameter of SPCAL.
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
static void PartyFromBank2ToSave(s32 unused);
static void PartyRemove(u8* party, u8* toRemove);
static void PartyAdd(u8* party, u8* toAdd);
static s32 FieldEventJoinSet(s16 entityId, s16 speed);
static s32 FieldEventSplitSet(s16 entityId, s16 x, s16 y, u8 direction, s16 speed);
static s32 FieldEventSplitJoinEndMove(s16 entityId);
static void FieldEventSplitJoinSetTurn(s16 entityId, u8 startDirection, u8 endDirection);
static s32 FieldEventSplitJoinEndTurn(s16 entityId);
static void FieldEventSplitJoinSetMove(s16 entityId, s16 x, s16 y, s16 speed, s16 copyPcPos);

char g_FieldDebugWordLabel[8] = "Word:";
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

char g_FieldDebugActorLabel[8];
u8 g_WindowReplaceBank[NUM_WINDOWS][NUM_WINDOW_PARAMS];
char g_DebugText[32];
char g_DebugMessageBuffer[288];
u16 g_SplitJoinOrigMoveSpeed[24]; // by model
u8 g_EntityForSplitJoin;
u8 g_FieldSavedScriptIds[MAX_ENTITIES][NUM_PRIORITIES];
u8 g_DebugActorTraced[MAX_ENTITIES];
s16 g_LockedMovieFrame;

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
        if (g_EntityToLine[entityId] == g_EntityToModel[entityId]) {
            FieldDebugStringCopy(g_DebugText, "Abst");
            if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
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
            if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
                SetDebugStrRowColor(pageId, 2, 3);
            }
        }
    } else {
        FieldDebugStringCopy(g_DebugText, "man=");
        FieldDebugStringHex2(g_EntityToModel[entityId], g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " dir=");
        FieldDebugStringHex2(ENTITY_MODEL(entityId).Dir, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetDebugStrRowColor(pageId, 2, 2);
        }
    }
    if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
        SetStrToDebugRow(pageId, 2, g_DebugText);
    }
    if (g_DebugActorFlags & DEBUG_WINDOW) {
        DebugPrintToFieldWindow(g_DebugText);
    }

    if (g_EntityToModel[entityId] != NO_MODEL) {
        FieldDebugStringCopy(g_DebugText, "X=");
        FieldDebugStringHex4(FROM_FIXED(ENTITY_MODEL(entityId).PosX), g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " Y=");
        FieldDebugStringHex4(FROM_FIXED(ENTITY_MODEL(entityId).PosY), g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 3, g_DebugText);
            SetDebugStrRowColor(pageId, 3, 1);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "Z=");
        FieldDebugStringHex4(FROM_FIXED(ENTITY_MODEL(entityId).PosZ), g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " I=");
        FieldDebugStringHex4(ENTITY_MODEL(entityId).PosI, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 4, g_DebugText);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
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
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 5, g_DebugText);
            SetDebugStrRowColor(pageId, 5, 7);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        if (ENTITY_MODEL(entityId).visible) {
            FieldDebugStringCopy(g_DebugText, "V");
        } else {
            FieldDebugStringCopy(g_DebugText, ".");
        }
        if (ENTITY_MODEL(entityId).TalkOff) {
            FieldDebugStringConcat(g_DebugText, ".");
        } else {
            FieldDebugStringConcat(g_DebugText, "T");
        }
        if (ENTITY_MODEL(entityId).SolidOff) {
            FieldDebugStringConcat(g_DebugText, ".");
        } else {
            FieldDebugStringConcat(g_DebugText, "S");
        }
        FieldDebugStringConcat(g_DebugText, ":TR");
        FieldDebugStringHex2(ENTITY_MODEL(entityId).TalkRange, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, ".SR");
        FieldDebugStringHex2(ENTITY_MODEL(entityId).SolidRange, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 6, g_DebugText);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "MS");
        FieldDebugStringHex4(ENTITY_MODEL(entityId).MoveSpeed, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " AS");
        FieldDebugStringHex4(ENTITY_MODEL(entityId).animSpeed, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 7, g_DebugText);
            SetDebugStrRowColor(pageId, 7, 7);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
    } else if (g_EntityToLine[entityId] != g_EntityToModel[entityId]) {
        FieldDebugStringCopy(g_DebugText, "AX");
        FieldDebugStringHex4(g_FieldLines[g_EntityToLine[entityId]].pos.x1, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " AY");
        FieldDebugStringHex4(g_FieldLines[g_EntityToLine[entityId]].pos.y1, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 3, g_DebugText);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "AZ");
        FieldDebugStringHex4(g_FieldLines[g_EntityToLine[entityId]].pos.z1, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 4, g_DebugText);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "BX");
        FieldDebugStringHex4(g_FieldLines[g_EntityToLine[entityId]].pos.x2, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " BY");
        FieldDebugStringHex4(g_FieldLines[g_EntityToLine[entityId]].pos.y2, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 5, g_DebugText);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "BZ");
        FieldDebugStringHex4(g_FieldLines[g_EntityToLine[entityId]].pos.z2, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 6, g_DebugText);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        SetStrToDebugRow(pageId, 7, "");
    } else if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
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
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 8, g_DebugText);
            SetDebugStrRowColor(pageId, 8, 3);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "B-R    X=");
        FieldDebugStringHex4(g_WalkmeshTriangles[g_FieldEntity[g_FieldState.pcModelId].PosI * 3].vx,
                             g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 9, g_DebugText);
            SetDebugStrRowColor(pageId, 9, 2);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "Y=");
        FieldDebugStringHex4(g_WalkmeshTriangles[g_FieldEntity[g_FieldState.pcModelId].PosI * 3].vy,
                             g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " Z=");
        FieldDebugStringHex4(g_WalkmeshTriangles[g_FieldEntity[g_FieldState.pcModelId].PosI * 3].vz,
                             g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 10, g_DebugText);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "R-G    X=");
        FieldDebugStringHex4(g_WalkmeshTriangles[g_FieldEntity[g_FieldState.pcModelId].PosI * 3 + 1].vx,
                             g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 11, g_DebugText);
            SetDebugStrRowColor(pageId, 11, 4);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "Y=");
        FieldDebugStringHex4(g_WalkmeshTriangles[g_FieldEntity[g_FieldState.pcModelId].PosI * 3 + 1].vy,
                             g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " Z=");
        FieldDebugStringHex4(g_WalkmeshTriangles[g_FieldEntity[g_FieldState.pcModelId].PosI * 3 + 1].vz,
                             g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 12, g_DebugText);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "G-B    X=");
        FieldDebugStringHex4(g_WalkmeshTriangles[g_FieldEntity[g_FieldState.pcModelId].PosI * 3 + 2].vx,
                             g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 13, g_DebugText);
            SetDebugStrRowColor(pageId, 13, 3);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "Y=");
        FieldDebugStringHex4(g_WalkmeshTriangles[g_FieldEntity[g_FieldState.pcModelId].PosI * 3 + 2].vy,
                             g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " Z=");
        FieldDebugStringHex4(g_WalkmeshTriangles[g_FieldEntity[g_FieldState.pcModelId].PosI * 3 + 2].vz,
                             g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 14, g_DebugText);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "Offset X=");
        FieldDebugStringHex4(ENTITY_MODEL(entityId).OffsetX, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 15, g_DebugText);
            SetDebugStrRowColor(pageId, 15, 2);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "Y=");
        FieldDebugStringHex4(ENTITY_MODEL(entityId).OffsetY, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " Z=");
        FieldDebugStringHex4(ENTITY_MODEL(entityId).OffsetZ, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 16, g_DebugText);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "SF");
        FieldDebugStringHex4(Savemap.memory_bank_1[0] | (Savemap.memory_bank_1[1] << 8), g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_pFieldState->characterLock) {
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
        if (g_pFieldState->battlesDisabled) {
            FieldDebugStringConcat(g_DebugText, ">");
        } else {
            FieldDebugStringConcat(g_DebugText, "*");
        }
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 17, g_DebugText);
            SetDebugStrRowColor(pageId, 17, 6);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
        FieldDebugStringCopy(g_DebugText, "DP ");
        FieldDebugStringHex4((u_long)g_FieldModelDataEnd >> 16, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, " ");
        FieldDebugStringHex4((u_long)g_FieldModelDataEnd & 0xFFFF, g_DebugMessageBuffer);
        FieldDebugStringConcat(g_DebugText, g_DebugMessageBuffer);
        if (g_FieldMusicLock) {
            FieldDebugStringConcat(g_DebugText, "M");
        }
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 18, g_DebugText);
            if ((u_long)g_FieldModelDataEnd >= (u_long)FIELD_LOAD_BUFFER) {
                if (Savemap.memory_bank_1[PLAY_FRAMES] & 0x10) {
                    SetDebugStrRowColor(pageId, 18, 5);
                } else {
                    SetDebugStrRowColor(pageId, 18, 3);
                }
            }
            // This always replaces the colour set above: how much is left below FIELD_LOAD_BUFFER
            if ((u_long)g_FieldModelDataEnd > (u_long)(void*)0x801ADFFF) {
                SetDebugStrRowColor(pageId, 18, 5);
            } else if ((u_long)g_FieldModelDataEnd > (u_long)(void*)0x801AAFFF) {
                SetDebugStrRowColor(pageId, 18, 4);
            } else if ((u_long)g_FieldModelDataEnd > (u_long)(void*)0x801A7FFF) {
                SetDebugStrRowColor(pageId, 18, 1);
            } else if ((u_long)g_FieldModelDataEnd > (u_long)(void*)0x801A3FFF) {
                SetDebugStrRowColor(pageId, 18, 3);
            } else if ((u_long)g_FieldModelDataEnd > (u_long)(void*)0x8019FFFF) {
                SetDebugStrRowColor(pageId, 18, 2);
            } else if ((u_long)g_FieldModelDataEnd > (u_long)(void*)0x80197FFF) {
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
        if (g_DebugCtrlPageOn | (g_DebugActorFlags & DEBUG_PAGE)) {
            SetStrToDebugRow(pageId, 19, g_DebugText);
            SetDebugStrRowColor(pageId, 19, 0);
        }
        if (g_DebugActorFlags & DEBUG_WINDOW) {
            DebugPrintToFieldWindow(g_DebugText);
        }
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
                SetStrToDebugRow(DEBUG_PAGE_WORD, (s16)param, g_DebugText);
            }
            if (g_DebugLevel & DEBUG_WINDOW) {
                DebugPrintToFieldWindow(g_DebugText);
            }
        }
    }
}

void FieldDebugPrintValue(const char* str, s32 val, s32 digits) {
    if (!(g_DebugActorFlags & DEBUG_TRACED_ONLY) || g_DebugActorTraced[g_CurrentEntity]) {
        FieldDebugStringCopy(g_DebugText, str);
        switch (digits) {
        case 1:
            FieldDebugStringHex1(val, g_DebugMessageBuffer);
            break;
        case 2:
            FieldDebugStringHex2(val, g_DebugMessageBuffer);
            break;
        case 4:
            FieldDebugStringHex4(val, g_DebugMessageBuffer);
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

// The four functions below reach the operands of an opcode.
// bankNibble: 1 to 6, the half byte of the bytes 1 to 3 of the opcode that holds the bank; bank 0 is a constant.
// param: place of the constant, or of the address in the bank.
static u8 FieldEventReadMemoryU8(s16 bankNibble, s16 param) {
    u8 value;
    u8 bankId;

    switch (bankNibble) {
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
    case BANK_CONST:
        value = GET_PARAM_U8(param);
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G cons=", value, 2);
        }
        return value;
    case BANK1_8:
    case BANK1_16: {
        s32 indx = GET_PARAM_U8(param);
        value = Savemap.memory_bank_1[indx];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", indx, 4);
            FieldDebugPrintValue("G glov=", value, 2);
        }
        return value;
    }
    case BANK2_8:
    case BANK2_16: {
        s32 indx = GET_PARAM_U8(param) | 0x100;
        value = Savemap.memory_bank_1[indx];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", indx, 4);
            FieldDebugPrintValue("G glov=", value, 2);
        }
        return value;
    }
    case BANK3_8:
    case BANK3_16: {
        s32 indx = GET_PARAM_U8(param) | 0x200;
        value = Savemap.memory_bank_1[indx];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", indx, 4);
            FieldDebugPrintValue("G glov=", value, 2);
        }
        return value;
    }
    case BANK4_8:
    case BANK4_16: {
        s32 indx = GET_PARAM_U8(param) | 0x300;
        value = Savemap.memory_bank_1[indx];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", indx, 4);
            FieldDebugPrintValue("G glov=", value, 2);
        }
        return value;
    }
    case BANK5_8:
    case BANK5_16: {
        s32 indx = GET_PARAM_U8(param) | 0x400;
        value = Savemap.memory_bank_1[indx];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", indx, 4);
            FieldDebugPrintValue("G glov=", value, 2);
        }
        return value;
    }
    case BANK_MAP_8:
    case BANK_MAP_16: {
        s32 indx = GET_PARAM_U8(param);
        value = g_FieldMapVars[indx];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", indx, 4);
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

    switch (bankNibble) {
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
    case BANK1_8:
    case BANK1_16: {
        s32 indx = GET_PARAM_U8(param);
        Savemap.memory_bank_1[indx] = value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", indx, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK2_8:
    case BANK2_16: {
        s32 indx = GET_PARAM_U8(param) | 0x100;
        Savemap.memory_bank_1[indx] = value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", indx, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK3_8:
    case BANK3_16: {
        s32 indx = GET_PARAM_U8(param) | 0x200;
        Savemap.memory_bank_1[indx] = value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", indx, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK4_8:
    case BANK4_16: {
        s32 indx = GET_PARAM_U8(param) | 0x300;
        Savemap.memory_bank_1[indx] = value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", indx, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK5_8:
    case BANK5_16: {
        s32 indx = GET_PARAM_U8(param) | 0x400;
        Savemap.memory_bank_1[indx] = value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", indx, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK_MAP_8:
    case BANK_MAP_16: {
        s32 indx = GET_PARAM_U8(param);
        g_FieldMapVars[indx] = value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", indx, 4);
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

    switch (bankNibble) {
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
    case BANK_CONST:
        GET_PARAM_16(value, param);
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G cons=", value, 4);
        }
        return value;
    case BANK1_8: {
        s32 indx = GET_PARAM_U8(param);
        value = Savemap.memory_bank_1[indx];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", indx, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK1_16: {
        s32 indx = GET_PARAM_U8(param);
        value = Savemap.memory_bank_1[indx];
        value |= Savemap.memory_bank_1[indx + 1] << 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", indx, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK2_8: {
        s32 indx = GET_PARAM_U8(param) | 0x100;
        value = Savemap.memory_bank_1[indx];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", indx, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK2_16: {
        s32 indx = GET_PARAM_U8(param) | 0x100;
        value = Savemap.memory_bank_1[indx];
        value |= Savemap.memory_bank_1[indx + 1] << 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", indx, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK3_8: {
        s32 indx = GET_PARAM_U8(param) | 0x200;
        value = Savemap.memory_bank_1[indx];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", indx, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK3_16: {
        s32 indx = GET_PARAM_U8(param) | 0x200;
        value = Savemap.memory_bank_1[indx];
        value |= Savemap.memory_bank_1[indx + 1] << 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", indx, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK4_8: {
        s32 indx = GET_PARAM_U8(param) | 0x300;
        value = Savemap.memory_bank_1[indx];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", indx, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK4_16: {
        s32 indx = GET_PARAM_U8(param) | 0x300;
        value = Savemap.memory_bank_1[indx];
        value |= Savemap.memory_bank_1[indx + 1] << 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", indx, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK5_8: {
        s32 indx = GET_PARAM_U8(param) | 0x400;
        value = Savemap.memory_bank_1[indx];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", indx, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK5_16: {
        s32 indx = GET_PARAM_U8(param) | 0x400;
        value = Savemap.memory_bank_1[indx];
        value |= Savemap.memory_bank_1[indx + 1] << 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", indx, 4);
            FieldDebugPrintValue("G glov=", value, 4);
        }
        return value;
    }
    case BANK_MAP_8: {
        s32 indx = GET_PARAM_U8(param);
        value = g_FieldMapVars[indx];
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", indx, 4);
            FieldDebugPrintValue("G mapv=", value, 4);
        }
        return value;
    }
    case BANK_MAP_16: {
        s32 indx = GET_PARAM_U8(param);
        value = g_FieldMapVars[indx];
        value |= g_FieldMapVars[indx + 1] << 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("G indx=", indx, 4);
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

    switch (bankNibble) {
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
    case BANK1_8: {
        s32 indx = GET_PARAM_U8(param);
        Savemap.memory_bank_1[indx] = (u8)value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", indx, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK1_16: {
        s32 indx = GET_PARAM_U8(param);
        Savemap.memory_bank_1[indx] = (u8)value;
        Savemap.memory_bank_1[indx + 1] = value >> 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", indx, 4);
            FieldDebugPrintValue("S glov=", value, 4);
        }
        return;
    }
    case BANK2_8: {
        s32 indx = GET_PARAM_U8(param) | 0x100;
        Savemap.memory_bank_1[indx] = (u8)value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", indx, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK2_16: {
        s32 indx = GET_PARAM_U8(param) | 0x100;
        Savemap.memory_bank_1[indx] = (u8)value;
        Savemap.memory_bank_1[indx + 1] = value >> 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", indx, 4);
            FieldDebugPrintValue("S glov=", value, 4);
        }
        return;
    }
    case BANK3_8: {
        s32 indx = GET_PARAM_U8(param) | 0x200;
        Savemap.memory_bank_1[indx] = (u8)value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", indx, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK3_16: {
        s32 indx = GET_PARAM_U8(param) | 0x200;
        Savemap.memory_bank_1[indx] = (u8)value;
        Savemap.memory_bank_1[indx + 1] = value >> 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", indx, 4);
            FieldDebugPrintValue("S glov=", value, 4);
        }
        return;
    }
    case BANK4_8: {
        s32 indx = GET_PARAM_U8(param) | 0x300;
        Savemap.memory_bank_1[indx] = (u8)value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", indx, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK4_16: {
        s32 indx = GET_PARAM_U8(param) | 0x300;
        Savemap.memory_bank_1[indx] = (u8)value;
        Savemap.memory_bank_1[indx + 1] = value >> 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", indx, 4);
            FieldDebugPrintValue("S glov=", value, 4);
        }
        return;
    }
    case BANK5_8: {
        s32 indx = GET_PARAM_U8(param) | 0x400;
        Savemap.memory_bank_1[indx] = (u8)value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", indx, 4);
            FieldDebugPrintValue("S glov=", value, 2);
        }
        return;
    }
    case BANK5_16: {
        s32 indx = GET_PARAM_U8(param) | 0x400;
        Savemap.memory_bank_1[indx] = (u8)value;
        Savemap.memory_bank_1[indx + 1] = value >> 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", indx, 4);
            FieldDebugPrintValue("S glov=", value, 4);
        }
        return;
    }
    case BANK_MAP_8: {
        s32 indx = GET_PARAM_U8(param);
        g_FieldMapVars[indx] = (u8)value;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", indx, 4);
            FieldDebugPrintValue("S mapv=", value, 2);
        }
        return;
    }
    case BANK_MAP_16: {
        s32 indx = GET_PARAM_U8(param);
        g_FieldMapVars[indx] = (u8)value;
        g_FieldMapVars[indx + 1] = value >> 8;
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("S indx=", indx, 4);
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

// This is called when the script tries to execute an invalid opcode
// called for opcodes:
// 0C 0D 1A 1B 1C 1D 1E 1F 44 46 4C 4E BE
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

/**
 @brief Opcode 0x5F - **WAIT1** - Wait 1 frame

 Memory layout:

 | 0x5F |
 @details
 Waits one frame and returns 1
 @note
 This does not emit a debug message.
 */
s32 OpcodeFuncWait1(void) {
    PC_INC(1);
    return 1;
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
 * g_FieldWaitCounter[g_CurrentEntity] == 0 by default. The opcode then
 * sets it to how many frames to wait before returning 1, which halts
 * execution of the script until next frame.
 *
 * If parameter == 0, the opcode behaves like WAIT1.
 *
 * The opcode is then called once per frame, decrementing the counter until it
 * reaches 1, at which point it's set to 0 and 0 is returned, which
 * tells the script parser to continue executing next opcode.
 */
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
    FieldEventWriteMemoryU8(1, 2, (u8)(FieldEventReadMemoryS16(2, 3) >> 8));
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
        offset += 256;
    case BANK4_8:
        offset += 256;
    case BANK3_8:
        offset += 256;
    case BANK2_8:
        offset += 256;
    case BANK1_8:
        if (offset >= 1280) {
            offset = 1279;
        }
        Savemap.memory_bank_1[offset] = value;
        break;
    case BANK_MAP_8:
        if (offset >= 256) {
            offset = 255;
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
        offset += 256;
    case BANK4_8:
        offset += 256;
    case BANK3_8:
        offset += 256;
    case BANK2_8:
        offset += 256;
    case BANK1_8:
        if (offset >= 1280) {
            offset = 1279;
        }
        value = Savemap.memory_bank_1[offset];
        break;
    case BANK_MAP_8:
        if (offset >= 256) {
            offset = 255;
        }
        value = g_FieldMapVars[offset];
        break;
    }

    FieldEventWriteMemoryU8(4, 5, value);
    PC_INC(7);
    return 0;
}

s32 OpcodeFuncSrchx(void) {
    s16 end;
    s16 start;
    s16 where;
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
        start += 256;
        end += 256;
    case BANK4_8:
        start += 256;
        end += 256;
    case BANK3_8:
        start += 256;
        end += 256;
    case BANK2_8:
        start += 256;
        end += 256;
    case BANK1_8:
        if (start >= 1280) {
            start = 1279;
        }
        if (end >= 1280) {
            end = 1279;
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
        if (start >= 256) {
            start = 255;
        }
        if (end >= 256) {
            end = 255;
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

/*
 * Field-script opcode SLIP: Enables or disables slipping along a line
 *
 * Slipping allows the player to slide along a wall when running
 * against it instead of stopping. The wall must previously have a
 * line defined alongside it with opcode LINE.
 */
s32 OpcodeFuncSlip(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("slip", 1);
    }
    g_FieldLines[g_EntityToLine[g_CurrentEntity]].slipDisabled = GET_PARAM_U8(1);
    PC_INC(2);
    return 0;
}

/*
 * Field-script opcode IF: If, 1 byte, unsigned
 *
 * Compares two u8 using a given logical operator.
 * Jumps given number of bytes ahead if the comparison is false.
 */
s32 OpcodeFuncIf(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("if", 5);
    }
    if (IfCheck()) {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("if=true", 0, 0);
        }
        // If comparison is true, continue executing next opcode.
        PC_INC(6);
    } else {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("if=false", 0, 0);
        }
        // If comparison is false, jump number of bytes give in last parameter
        // from last parameter.
        PC_INC(GET_PARAM_U8(5) + 5);
    }
    return 0;
}

/*
 * Field-script opcode LIF: Long If, 1 byte, unsigned
 *
 * Compares two u8 using a given logical operator.
 * Identical to IF except that the jump parameter is s16, allowing for longer
 * jumps.
 */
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

static u32 IfCheck(void) {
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
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("ope err=", ope, 2);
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

/*
 * Field-script opcode LIF2: Long if, 2 bytes, signed
 *
 * Compares two s16 using a given logical operator.
 */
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

// Only the low byte of the result counts: a bit above 7 is never seen by &, ^, | and the bit tests
static u32 If2CheckSigned(void) {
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
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("ope err=", ope, 2);
        }
        break;
    }
    return result;
}

/*
 * Field-script opcode IF2U: If, 2 bytes, unsigned
 *
 * Compares two u16 using a given logical operator.
 */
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

/*
 * Field-script opcode LIF2U: Long if, 2 bytes, unsigned
 *
 * Compares two u16 using a given logical operator.
 */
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
    switch (ope) {
    case IF_EQ:
        result = (u16)FieldEventReadMemoryS16(1, 2) == (u16)FieldEventReadMemoryS16(2, 4);
        break;
    case IF_NOT_EQ:
        result = (u16)FieldEventReadMemoryS16(1, 2) != (u16)FieldEventReadMemoryS16(2, 4);
        break;
    case IF_GT:
        result = (u16)FieldEventReadMemoryS16(1, 2) > (u16)FieldEventReadMemoryS16(2, 4);
        break;
    case IF_LT:
        result = (u16)FieldEventReadMemoryS16(1, 2) < (u16)FieldEventReadMemoryS16(2, 4);
        break;
    case IF_GTE:
        result = (u16)FieldEventReadMemoryS16(1, 2) >= (u16)FieldEventReadMemoryS16(2, 4);
        break;
    case IF_LTE:
        result = (u16)FieldEventReadMemoryS16(1, 2) <= (u16)FieldEventReadMemoryS16(2, 4);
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
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("ope err=", ope, 2);
        }
        break;
    }
    return result;
}

/*
 * Field-script opcode KEY!: Key check
 *
 * Jumps ahead given number of bytes if given key(s) are not active.
 * All key opcodes only check the lower half word which contains the keys
 * for controller 1.
 */
s32 OpcodeFuncKeyEx(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("key!", 3);
    }
    if (GET_PARAM_U8(2) & KEY_MAPPED) {
        return KeyCheck((u16)g_pFieldState->activeKeys);
    }
    return KeyCheck((u16)g_pFieldState->activeKeysRaw);
}

/*
 * Field-script opcode KEYON: Key On
 *
 * Checks keys that player pressed this frame.
 */
s32 OpcodeFuncKeyon(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("keyon", 3);
    }
    if (GET_PARAM_U8(2) & KEY_MAPPED) {
        return KeyCheck((u16)g_pFieldState->pressedKeys);
    }
    return KeyCheck((u16)g_pFieldState->pressedKeysRaw);
}

/*
 * Field-script opcode KEYOF: Key Off
 *
 * Checks keys that player released this frame.
 */
s32 OpcodeFuncKeyof(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("keyof", 3);
    }
    if (GET_PARAM_U8(2) & KEY_MAPPED) {
        return KeyCheck((u16)g_pFieldState->releasedKeys);
    }
    return KeyCheck((u16)g_pFieldState->releasedKeysRaw);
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
    if (charId == CHAR_EMPTY) {
        entityId = NO_ENTITY;
    } else {
        entityId = g_CharIdToEntity[charId];
    }
    return FieldEventRequest(REQUEST_NO_WAIT, entityId, GET_PRIORITY(GET_PARAM_U8(2)), GET_SCRIPTID(GET_PARAM_U8(2)));
}

s32 OpcodeFuncPrqsw(void) {
    u8 charId;
    u8 entityId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("prqsw", 2);
    }
    charId = FIELD_PARTY(GET_PARAM_U8(1));
    if (charId == CHAR_EMPTY) {
        entityId = NO_ENTITY;
    } else {
        entityId = g_CharIdToEntity[charId];
    }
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
    if (charId == CHAR_EMPTY) {
        entityId = NO_ENTITY;
    } else {
        entityId = g_CharIdToEntity[charId];
    }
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
    u16 (*savedPC)[NUM_PRIORITIES];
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

s32 OpcodeFuncMjump(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mjump", 8);
    }

    switch (g_pFieldState->eventCmd) {
    case EVTCMD_NONE:
        g_pFieldState->eventCmd = EVTCMD_FIELD_MAP_CHANGE;
        g_pFieldState->eventCmdState = EVTCMDST_IDLE;
        GET_PARAM_16(g_pFieldState->eventCmdParam, 1);
        GET_PARAM_16(g_pFieldState->pcPosX, 3);
        GET_PARAM_16(g_pFieldState->pcPosY, 5);
        GET_PARAM_16(g_pFieldState->pcPosI, 7);
        g_pFieldState->pcDirection = GET_PARAM_U8(9);
        return 1;
    case EVTCMD_FIELD_MAP_CHANGE:
        if (g_pFieldState->eventCmdState == EVTCMDST_DONE) {
            PC_INC(10);
            g_pFieldState->eventCmd = EVTCMD_NONE;
            return 0;
        }
    }
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("evt cmd=", g_pFieldState->eventCmd, 2);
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

    switch (g_pFieldState->eventCmd) {
    case EVTCMD_NONE:
        g_pFieldState->eventCmd = EVTCMD_LOAD_MINIGAME;
        g_pFieldState->eventCmdState = EVTCMDST_IDLE;
        // Set field map and PC position the minigame will exit to once it's done
        GET_PARAM_16(g_pFieldState->eventCmdParam, 1);
        GET_PARAM_16(g_pFieldState->pcPosX, 3);
        GET_PARAM_16(g_pFieldState->pcPosY, 5);
        GET_PARAM_16(g_pFieldState->pcPosI, 7);
        g_pFieldState->pcDirection = GET_PARAM_U8(9);
        FIELD_MINIGAME(*g_pFieldState) = GET_PARAM_U8(10);
        return 1;
    case EVTCMD_LOAD_MINIGAME:
        if (g_pFieldState->eventCmdState == EVTCMDST_DONE) {
            PC_INC(11);
            g_pFieldState->eventCmd = EVTCMD_NONE;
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

    switch (g_pFieldState->eventCmd) {
    case EVTCMD_NONE:
        FieldWindowResetTextAll();
        g_pFieldState->eventCmd = EVTCMD_ENTERING_BATTLE;
        g_pFieldState->eventCmdParam = FieldEventReadMemoryS16(2, 2);
        g_pFieldState->eventCmdState = EVTCMDST_IDLE;
        g_FieldEventReinit = 1;
        return 1;
    case EVTCMD_ENTERING_BATTLE:
        if (g_pFieldState->eventCmdState == EVTCMDST_DONE) {
            PC_INC(4);
            g_pFieldState->eventCmd = EVTCMD_NONE;
            g_pFieldState->eventCmdState = EVTCMDST_IDLE;
            return 0;
        }
        break;
    }
    return 1;
}

void FieldEventClearAkaoStruct(void) {
    s32 i;
    AkaoCmd* cmd;

    cmd = &g_AkaoCmd;
    cmd->opcode = 0;
    for (i = 0; i < 6; i++) {
        cmd->params[i] = 0;
    }
}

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
    // The bank is in the last half byte, the one before is not used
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
    // The bank is in the last half byte, the one before is not used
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
    // Indexes into AKAO block of field file which contains the list of music
    // tracks available for current field.
    u8 akaoId;

    if (g_FieldMusicLock == 0) {
        akaoId = GET_PARAM_U8(1);
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("music=", akaoId, 2);
        }
        g_AkaoCmd.params[0] = (u_long)((u8*)g_FieldScripts + GetExtraBlockOffset(akaoId));
        g_pFieldState->nextFieldMusic = (u8*)g_AkaoCmd.params[0];
        AkaoExec();
    }
    PC_INC(2);
    return 0;
}

static u32 GetExtraBlockOffset(s16 extraId) {
    u_long entry;
    u32 offset;

    entry = extraId * 4 + g_FieldScripts->numEntities * ENTITY_NAME_SIZE + (u_long)g_FieldScripts;
    offset = ((u8*)entry)[sizeof(FieldScriptHeader)];
    offset |= ((u8*)entry)[sizeof(FieldScriptHeader) + 1] << 8;
    offset |= ((u8*)entry)[sizeof(FieldScriptHeader) + 2] << 16;
    offset |= ((u8*)entry)[sizeof(FieldScriptHeader) + 3] << 24;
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
        g_pFieldState->nextBattleMusic = (u8*)g_FieldScripts + GetExtraBlockOffset(akaoId);
    } else {
        g_pFieldState->nextBattleMusic = NULL;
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
            FieldDebugPrintValue("bmusic=", akaoId, 2);
        }
        g_pFieldState->nextFieldMusic = (u8*)g_FieldScripts + GetExtraBlockOffset(akaoId);
    } else {
        g_pFieldState->nextFieldMusic = NULL;
    }
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncTutor(void) {
    u8 tutorialId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("tutor", 1);
    }

    if (g_pFieldState->eventCmd == EVTCMD_NONE) {
        g_pFieldState->eventCmd = EVTCMD_PARTY_MENU;
        g_pFieldState->eventCmdParam = 1; // Tells party menu module to start tutorial.
        g_pFieldState->eventCmdState = EVTCMDST_IDLE;
        g_FieldEventReinit = 1;
        tutorialId = GET_PARAM_U8(1);
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("data=", tutorialId, 2);
        }
        g_MenuTutorial = (GetExtraBlockOffset(tutorialId) + (u8*)g_FieldScripts);
        return 1;
    }

    if (g_pFieldState->eventCmd == EVTCMD_PARTY_MENU) {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("evt result=", g_pFieldState->eventCmdState, 2);
        }
        if (g_pFieldState->eventCmdState == EVTCMDST_DONE) {
            g_pFieldState->eventCmd = EVTCMD_NONE;
            g_pFieldState->eventCmdState = EVTCMDST_IDLE;
            PC_INC(2);
            return 0;
        }
    }
    return 1;
}

/*
 * Field-script opcode MULCK (0xF5): set the music lock.
 *
 * While g_FieldMusicLock is nonzero the MUSIC/FMUSC opcodes skip handing the
 * song to the sound engine, so the field music stays as it is until a later
 * MULCK 0 (or a reset) clears it again.
 */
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
    g_pFieldState->backgroundMovieEnabled = GET_PARAM_U8(1);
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
 * Field-script opcode DSKCG: request a disc change.
 *
 * Runs as a small state machine on the field main-loop step:
 * on first execution it stores the requested disc number and switches the
 * field loop into the disc-change step (EVTCMD_CD_CHANGE), then keeps
 * returning 1 (opcode not finished) until the loop reports the swap is done
 * (EVTCMDST_DONE). Only then does the script advance past the opcode.
 */
s32 OpcodeFuncDskcg(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("dskcg", 1);
    }
    switch (g_pFieldState->eventCmd) {
    case EVTCMD_NONE:
        g_pFieldState->eventCmd = EVTCMD_CD_CHANGE;
        Savemap.memory_bank_4[REQUESTED_DISC] = GET_PARAM_U8(1);
        return 1;
    case EVTCMD_CD_CHANGE:
        if (g_pFieldState->eventCmdState == EVTCMDST_DONE) {
            g_pFieldState->eventCmd = EVTCMD_NONE;
            PC_INC(2);
            return 0;
        }
        return 1;
    default:
        return 1;
    }
}

/*
 * Field-script opcode UC: lock or unlock player control.
 *
 * A nonzero operand freezes the player character; on unlock the
 * player's model goes back to its default animation.
 */
s32 OpcodeFuncUc(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("uc", 1);
    }
    g_CharacterLock = g_pFieldState->characterLock = GET_PARAM_U8(1);
    if (g_CharacterLock == 0) {
        g_FieldModelAnimStatus[g_pFieldState->pcModelId] = ANIMSTATUS_DEFAULT_LOOP;
    }
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncBtlon(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("btlon", 1);
    }
    g_pFieldState->battlesDisabled = GET_PARAM_U8(1);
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
    g_pFieldState->eventCmdState = EVTCMDST_IDLE;
    return 1;
}

/*
 * Field-script opcode CC: hand player control to another entity.
 *
 * The operand is a script entity id; if that entity has a field model
 * assigned (g_EntityToModel entry != NO_MODEL) it becomes the new player model.
 */
s32 OpcodeFuncCc(void) {
    u8 entityId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("cc", 1);
    }
    entityId = GET_PARAM_U8(1);
    if (g_EntityToModel[entityId] != NO_MODEL) {
        g_pFieldState->pcModelId = g_EntityToModel[entityId];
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
    THIS_MODEL_ID = g_FieldModelCount++;
    THIS_MODEL.charId = GET_PARAM_U8(1);
    THIS_MODEL.visible = 1;
    THIS_MODEL.entityId = g_CurrentEntity;
    PC_INC(2);
    return 0;
}

/*
 * Field-script opcode DFANM: set a model's default (looping) animation.
 *
 * Stores the animation id and playback speed (per-model base speed divided
 * by the speed operand) for the model attached to the executing entity.
 * A model holding the last frame of a script animation is
 * released so the new default animation starts playing.
 */
s32 OpcodeFuncDfanm(void) {
    u8 modelIdx;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("dfanm", 2);
    }
    if (THIS_MODEL_ID != NO_MODEL) {
        g_FieldModelAnimId[THIS_MODEL_ID] = GET_PARAM_U8(1);
        g_FieldModelEffAnimSpeed[THIS_MODEL_ID] = g_FieldModelBaseAnimSpeed[THIS_MODEL_ID] / GET_PARAM_U8(2);
        modelIdx = THIS_MODEL_ID;
        if (g_FieldModelAnimStatus[modelIdx] == ANIMSTATUS_HOLD_FRAME) {
            g_FieldModelAnimStatus[modelIdx] = ANIMSTATUS_DEFAULT_LOOP;
        }
    }
    PC_INC(3);
    return 1;
}

/*
 * Field-script opcode CCANM: set one of the player animation ids
 * (0: idle, 1: walk, 2: run) used while the player controls a model.
 */
s32 OpcodeFuncCcanm(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("ccanm", 3);
    }
    switch (GET_PARAM_U8(3)) {
    case ANIM_STAND:
        g_pFieldState->idleAnimId = GET_PARAM_U8(1);
        break;
    case ANIM_WALK:
        g_pFieldState->walkAnimId = GET_PARAM_U8(1);
        break;
    case ANIM_RUN:
        g_pFieldState->runAnimId = GET_PARAM_U8(1);
        break;
    }
    PC_INC(4);
    return 0;
}

/*
 * Starts the animation requested by the current ANIME-style opcode on the
 * model attached to the executing entity: animation id from the first
 * operand, playback speed from the per-model base speed divided by the
 * second operand, frame counter rewound and the last frame looked up in
 * the animation header of the model's file.
 */
static void StartModelAnimation(void) {
    FieldModelAnimation* anims;
    FieldModel* model;

    THIS_MODEL.activeAnimId = GET_PARAM_U8(1);
    THIS_MODEL.animSpeed = g_FieldModelBaseAnimSpeed[THIS_MODEL_ID] / GET_PARAM_U8(2);
    THIS_MODEL.animCurrentFrame = 0;

    model = &g_FieldModelData->models[g_FieldModelLoaderData[THIS_MODEL_ID].modelEntryIndex];
    anims = (FieldModelAnimation*)(model->modelData + model->animationOffset);
    THIS_MODEL.animLastFrame = anims[g_FieldEntity[THIS_MODEL_ID].activeAnimId].frameCount - 1;
}

/*
 * Field-script opcode ANIME1/ANIME2: play an animation on the entity's
 * model. g_FieldCurrentOpcode tells which opcode invoked the handler: ANIME2
 * starts the animation and lets the script continue, while ANIME1 blocks until
 * the animation has ended. Then the model returns to its default animation.
 */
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

/*
 * Field-script opcode ANIM!1/ANIM!2: like ANIME1/ANIME2 but the model
 * keeps holding the last frame once the animation completes instead of
 * returning to its default animation.
 */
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
        if (g_FieldCurrentOpcode == OPCODE_ANIM_EX2) {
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
        THIS_MODEL.animCurrentFrame = ANIM_SPEED_ONE * (GET_PARAM_U8(2) / speed);

        model = &g_FieldModelData->models[g_FieldModelLoaderData[THIS_MODEL_ID].modelEntryIndex];
        anims = (FieldModelAnimation*)(model->modelData + model->animationOffset);
        animationLastFrame = anims[g_FieldEntity[THIS_MODEL_ID].activeAnimId].frameCount - 1;
        requestedLastFrame = GET_PARAM_U8(3) / speed;
        if (animationLastFrame < requestedLastFrame) {
            THIS_MODEL.animLastFrame = animationLastFrame;
        } else {
            THIS_MODEL.animLastFrame = requestedLastFrame;
        }

        if (g_FieldCurrentOpcode == OPCODE_CANIM2) {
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
        THIS_MODEL.animCurrentFrame = ANIM_SPEED_ONE * GET_PARAM_U8(2);

        model = &g_FieldModelData->models[g_FieldModelLoaderData[THIS_MODEL_ID].modelEntryIndex];
        animations = (FieldModelAnimation*)(model->modelData + model->animationOffset);
        animationLastFrame = animations[g_FieldEntity[THIS_MODEL_ID].activeAnimId].frameCount - 1;
        requestedLastFrame = GET_PARAM_U8(3) / speed;
        if (animationLastFrame < requestedLastFrame) {
            THIS_MODEL.animLastFrame = animationLastFrame;
        } else {
            THIS_MODEL.animLastFrame = requestedLastFrame;
        }

        if (g_FieldCurrentOpcode == OPCODE_CANM_EX2) {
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

s32 OpcodeFuncMove(void) {
    FieldEntity* entity;
    FieldModel* model;
    FieldModelAnimation* anims;
    s32 modelEntryId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("move", 5);
    }

    if (THIS_MODEL_ID == NO_MODEL) {
        PC_INC(6);
        return 0;
    }

    THIS_MODEL.ActionArg = 0;
    THIS_MODEL.DirLock = 0;
    THIS_MODEL.MoveEndX = TO_FIXED(FieldEventReadMemoryS16(1, 2));
    THIS_MODEL.MoveEndY = TO_FIXED(FieldEventReadMemoryS16(2, 4));
    entity = &THIS_MODEL;
    if (g_pFieldState->currentFieldScale * 3 < entity->MoveSpeed) {
        if (entity->activeAnimId != ANIM_RUN) {
            entity->activeAnimId = ANIM_RUN;
            THIS_MODEL.animSpeed = ANIM_SPEED_ONE;
            THIS_MODEL.animCurrentFrame = 0;

            modelEntryId = g_FieldModelLoaderData[THIS_MODEL_ID].modelEntryIndex;
            model = &g_FieldModelData->models[modelEntryId];
            anims = (FieldModelAnimation*)(model->modelData + model->animationOffset);
            THIS_MODEL.animLastFrame = anims[g_FieldEntity[THIS_MODEL_ID].activeAnimId].frameCount - 1;
        }
    } else {
        if (entity->activeAnimId != ANIM_WALK) {
            entity->activeAnimId = ANIM_WALK;
            THIS_MODEL.animSpeed = ANIM_SPEED_ONE;
            THIS_MODEL.animCurrentFrame = 0;

            modelEntryId = g_FieldModelLoaderData[THIS_MODEL_ID].modelEntryIndex;
            model = &g_FieldModelData->models[modelEntryId];
            anims = (FieldModelAnimation*)(model->modelData + model->animationOffset);
            THIS_MODEL.animLastFrame = anims[g_FieldEntity[THIS_MODEL_ID].activeAnimId].frameCount - 1;
        }
    }
    g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_SCRIPTED_LOOP;

    if (THIS_MODEL.scriptedMoveMode == SMODE_WALK) {
        switch (THIS_MODEL.ActionState) {
        case ACTION_RUNNING:
            return 1;
        case ACTION_DONE:
            THIS_MODEL.scriptedMoveMode = SMODE_NONE;
            THIS_MODEL.ActionState = ACTION_START;
            g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_DEFAULT_LOOP;
            PC_INC(6);
            return 0;
        }
    }
    THIS_MODEL.scriptedMoveMode = SMODE_WALK;
    THIS_MODEL.ActionState = ACTION_START;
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

    THIS_MODEL.ActionArg = 0;
    THIS_MODEL.DirLock = 0;
    THIS_MODEL.MoveEndX = TO_FIXED(FieldEventReadMemoryS16(1, 2));
    THIS_MODEL.MoveEndY = TO_FIXED(FieldEventReadMemoryS16(2, 4));

    if (THIS_MODEL.scriptedMoveMode == SMODE_WALK) {
        switch (THIS_MODEL.ActionState) {
        case ACTION_RUNNING:
            return 1;
        case ACTION_DONE:
            THIS_MODEL.scriptedMoveMode = SMODE_NONE;
            THIS_MODEL.ActionState = ACTION_START;
            PC_INC(6);
            return 0;
        }
    }
    THIS_MODEL.scriptedMoveMode = SMODE_WALK;
    THIS_MODEL.ActionState = ACTION_START;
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

    THIS_MODEL.ActionArg = 0;
    THIS_MODEL.DirLock = 1;
    THIS_MODEL.MoveEndX = TO_FIXED(FieldEventReadMemoryS16(1, 2));
    THIS_MODEL.MoveEndY = TO_FIXED(FieldEventReadMemoryS16(2, 4));

    if (THIS_MODEL.scriptedMoveMode == SMODE_WALK) {
        switch (THIS_MODEL.ActionState) {
        case ACTION_RUNNING:
            return 1;
        case ACTION_DONE:
            THIS_MODEL.DirLock = 0;
            THIS_MODEL.scriptedMoveMode = SMODE_NONE;
            THIS_MODEL.ActionState = ACTION_START;
            PC_INC(6);
            return 0;
        }
    }
    THIS_MODEL.scriptedMoveMode = SMODE_WALK;
    THIS_MODEL.ActionState = ACTION_START;
    return 1;
}

s32 OpcodeFuncFcfix(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("fcfix", 1);
    }

    if (THIS_MODEL_ID != NO_MODEL) {
        THIS_MODEL.DirLock = GET_PARAM_U8(1);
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
        switch (THIS_MODEL.ActionState) {
        case ACTION_RUNNING:
            return 1;
        case ACTION_DONE:
            THIS_MODEL.scriptedMoveMode = SMODE_NONE;
            THIS_MODEL.ActionState = ACTION_START;
            PC_INC(11);
            return 0;
        }
    }

    THIS_MODEL.scriptedMoveMode = SMODE_JUMP;
    THIS_MODEL.ActionState = ACTION_START;
    THIS_MODEL.MoveEndX = TO_FIXED(FieldEventReadMemoryS16(1, 3));
    THIS_MODEL.MoveEndY = TO_FIXED(FieldEventReadMemoryS16(2, 5));
    THIS_MODEL.MoveEndI = FieldEventReadMemoryS16(3, 7);
    THIS_MODEL.MoveSteps = FieldEventReadMemoryS16(4, 9);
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

    switch (g_pFieldEntity[modelId].scriptedMoveMode) {
    case SMODE_LADDER_V:
    case SMODE_LADDER_H:
        switch (g_pFieldEntity[modelId].ActionState) {
        case ACTION_RUNNING:
            return 1;
        case ACTION_DONE:
            g_pFieldEntity[modelId].scriptedMoveMode = SMODE_NONE;
            THIS_MODEL.ActionState = ACTION_START;
            PC_INC(15);
            return 0;
        }
        break;
    }

    switch (GET_PARAM_U8(11)) {
    case LADDER_VERTICAL:
        THIS_MODEL.scriptedMoveMode = SMODE_LADDER_V;
        THIS_MODEL.ActionArg = 0;
        break;
    case LADDER_VERTICAL_FLIPPED:
        THIS_MODEL.scriptedMoveMode = SMODE_LADDER_V;
        THIS_MODEL.ActionArg = 1;
        break;
    case LADDER_HORIZONTAL:
        THIS_MODEL.scriptedMoveMode = SMODE_LADDER_H;
        THIS_MODEL.ActionArg = 0;
        break;
    case LADDER_HORIZONTAL_FLIPPED:
        THIS_MODEL.scriptedMoveMode = SMODE_LADDER_H;
        THIS_MODEL.ActionArg = 1;
        break;
    }
    THIS_MODEL.ActionState = ACTION_START;
    THIS_MODEL.MoveEndX = TO_FIXED(FieldEventReadMemoryS16(1, 3));
    THIS_MODEL.MoveEndY = TO_FIXED(FieldEventReadMemoryS16(2, 5));
    THIS_MODEL.MoveEndZ = TO_FIXED(FieldEventReadMemoryS16(3, 7));
    THIS_MODEL.MoveEndI = FieldEventReadMemoryS16(4, 9);
    THIS_MODEL.activeAnimId = GET_PARAM_U8(12);
    THIS_MODEL.animSpeed = g_FieldModelBaseAnimSpeed[THIS_MODEL_ID] / GET_PARAM_U8(14);
    THIS_MODEL.animCurrentFrame = 0;
    {
        FieldModel* entry = &g_FieldModelData->models[g_FieldModelLoaderData[THIS_MODEL_ID].modelEntryIndex];
        FieldModelAnimation* anims = (FieldModelAnimation*)(entry->modelData + entry->animationOffset);
        THIS_MODEL.animLastFrame = anims[g_FieldEntity[THIS_MODEL_ID].activeAnimId].frameCount - 1;
    }
    g_FieldModelAnimStatus[THIS_MODEL_ID] = ANIMSTATUS_DEFAULT_LOOP;
    THIS_MODEL.Dir = GET_PARAM_U8(13);
    return 1;
}

s32 OpcodeFuncPmova(void) {
    u8 entityId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("pmova", 1);
    }
    if (FIELD_PARTY(GET_PARAM_U8(1)) == CHAR_EMPTY) {
        entityId = NO_ENTITY;
    } else {
        entityId = g_CharIdToEntity[FIELD_PARTY(GET_PARAM_U8(1))];
    }
    return FieldMoveToEntityUpdate(entityId);
}

s32 OpcodeFuncMova(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mova", 1);
    }
    return FieldMoveToEntityUpdate(GET_PARAM_U8(1));
}

static s32 FieldMoveToEntityUpdate(u8 entityId) {
    FieldModel* entry;
    FieldModelAnimation* anims;
    s32 entryId;
    u8 modelId;
    u8 targetModelId;

    if (THIS_MODEL_ID == NO_MODEL || (targetModelId = g_EntityToModel[entityId]) == NO_MODEL) {
        PC_INC(2);
        return 0;
    }

    THIS_MODEL.ActionArg = g_pFieldEntity[targetModelId].SolidRange;
    THIS_MODEL.DirLock = 0;
    THIS_MODEL.MoveEndX = ENTITY_MODEL(entityId).PosX;
    THIS_MODEL.MoveEndY = ENTITY_MODEL(entityId).PosY;

    if (THIS_MODEL.scriptedMoveMode == SMODE_WALK) {
        switch (THIS_MODEL.ActionState) {
        case ACTION_RUNNING:
            if (g_pFieldState->currentFieldScale * 3 < THIS_MODEL.MoveSpeed) {
                if (THIS_MODEL.activeAnimId != ANIM_RUN) {
                    THIS_MODEL.activeAnimId = ANIM_RUN;
                    THIS_MODEL.animSpeed = ANIM_SPEED_ONE;
                    THIS_MODEL.animCurrentFrame = 0;

                    modelId = THIS_MODEL_ID;
                    entryId = g_FieldModelLoaderData[modelId].modelEntryIndex;
                    entry = &g_FieldModelData->models[entryId];
                    anims = (FieldModelAnimation*)(entry->modelData + entry->animationOffset);
                    g_pFieldEntity[modelId].animLastFrame = anims[g_FieldEntity[modelId].activeAnimId].frameCount - 1;
                }
            } else if (THIS_MODEL.activeAnimId != ANIM_WALK) {
                THIS_MODEL.activeAnimId = ANIM_WALK;
                THIS_MODEL.animSpeed = ANIM_SPEED_ONE;
                THIS_MODEL.animCurrentFrame = 0;

                modelId = THIS_MODEL_ID;
                entryId = g_FieldModelLoaderData[modelId].modelEntryIndex;
                entry = &g_FieldModelData->models[entryId];
                anims = (FieldModelAnimation*)(entry->modelData + entry->animationOffset);
                g_pFieldEntity[modelId].animLastFrame = anims[g_FieldEntity[modelId].activeAnimId].frameCount - 1;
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
    THIS_MODEL.ActionState = ACTION_START;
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
    if (FIELD_PARTY(GET_PARAM_U8(1)) == CHAR_EMPTY) {
        entityId = NO_ENTITY;
    } else {
        entityId = g_CharIdToEntity[FIELD_PARTY(GET_PARAM_U8(1))];
    }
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
    start.vx = FROM_FIXED(THIS_MODEL.PosX);
    start.vy = FROM_FIXED(THIS_MODEL.PosY);
    start.vz = FROM_FIXED(THIS_MODEL.PosZ);
    target.vx = FROM_FIXED(ENTITY_MODEL(entityId).PosX);
    target.vy = FROM_FIXED(ENTITY_MODEL(entityId).PosY);
    target.vz = FROM_FIXED(ENTITY_MODEL(entityId).PosZ);
    if (start.vx == target.vx && start.vy == target.vy) {
        start.vx++;
    }
    THIS_MODEL.Dir = FieldEntityDirByVec(&start, &target, &distance);
    THIS_MODEL.TurnType = OMODE_INSTANT;
    THIS_MODEL.TurnStep = 0;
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
    if (FIELD_PARTY(GET_PARAM_U8(1)) == CHAR_EMPTY) {
        entityId = NO_ENTITY;
    } else {
        entityId = g_CharIdToEntity[FIELD_PARTY(GET_PARAM_U8(1))];
    }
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
    if (THIS_MODEL.TurnType == OMODE_DONE) {
        THIS_MODEL.TurnType = OMODE_INSTANT;
        THIS_MODEL.TurnStep = 0;
        THIS_MODEL.TurnSteps = 0;
        PC_INC(4);
        return 0;
    }
    if (THIS_MODEL.TurnStep == 0 || THIS_MODEL.TurnType != OMODE_SMOOTH || THIS_MODEL.TurnSteps != GET_PARAM_U8(2)) {
        THIS_MODEL.TurnStart = THIS_MODEL.Dir;
        THIS_MODEL.TurnType = OMODE_SMOOTH;
        THIS_MODEL.TurnSteps = GET_PARAM_U8(2);
        start.vx = FROM_FIXED(THIS_MODEL.PosX);
        start.vy = FROM_FIXED(THIS_MODEL.PosY);
        start.vz = FROM_FIXED(THIS_MODEL.PosZ);
        target.vx = FROM_FIXED(ENTITY_MODEL(entityId).PosX);
        target.vy = FROM_FIXED(ENTITY_MODEL(entityId).PosY);
        target.vz = FROM_FIXED(ENTITY_MODEL(entityId).PosZ);
        if (start.vx == target.vx && start.vy == target.vy) {
            start.vx++;
        }
        THIS_MODEL.TurnEnd = FieldEntityDirByVec(&start, &target, &distance);
        switch (GET_PARAM_U8(3)) {
        case TURN_SHORTEST:
            end = THIS_MODEL.TurnEnd;
            begin = THIS_MODEL.TurnStart;
            diff = end - begin;
            magnitude = diff;
            if (diff < 0) {
                magnitude = ~diff + 1;
            }
            if (magnitude > FULL_TURN / 2) {
                if (end > begin) {
                    THIS_MODEL.TurnEnd = end - FULL_TURN;
                } else {
                    THIS_MODEL.TurnEnd = end + FULL_TURN;
                }
            }
            break;
        case TURN_LEFT:
            if (THIS_MODEL.Dir < THIS_MODEL.TurnEnd) {
                THIS_MODEL.TurnEnd -= FULL_TURN;
            }
            break;
        case TURN_RIGHT:
            if (THIS_MODEL.TurnEnd < THIS_MODEL.Dir) {
                THIS_MODEL.TurnEnd += FULL_TURN;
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

        THIS_MODEL.OffsetStep = 0;
        THIS_MODEL.OffsetSteps = FieldEventReadMemoryS16(4, 10);
        THIS_MODEL.OffsetEndX = FieldEventReadMemoryS16(1, 4);
        THIS_MODEL.OffsetEndY = FieldEventReadMemoryS16(2, 6);
        THIS_MODEL.OffsetEndZ = FieldEventReadMemoryS16(3, 8);

        if (THIS_MODEL.OffsetType = GET_PARAM_U8(3)) {
            THIS_MODEL.OffsetStartX = THIS_MODEL.OffsetX;
            THIS_MODEL.OffsetStartY = THIS_MODEL.OffsetY;
            THIS_MODEL.OffsetStartZ = THIS_MODEL.OffsetZ;
        } else {
            THIS_MODEL.OffsetX = THIS_MODEL.OffsetEndX;
            THIS_MODEL.OffsetY = THIS_MODEL.OffsetEndY;
            THIS_MODEL.OffsetZ = THIS_MODEL.OffsetEndZ;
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
    if (THIS_MODEL.OffsetType == OMODE_INSTANT || THIS_MODEL.OffsetType == OMODE_DONE) {
        THIS_MODEL.OffsetType = OMODE_INSTANT;
        THIS_MODEL.OffsetStep = 0;
        THIS_MODEL.OffsetSteps = 0;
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

    switch (THIS_MODEL.TurnType) {
    case OMODE_INSTANT:
        PC_INC(1);
        return 0;
    case OMODE_DONE:
        THIS_MODEL.TurnType = OMODE_INSTANT;
        THIS_MODEL.TurnStep = 0;
        THIS_MODEL.TurnSteps = 0;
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
        if (THIS_MODEL.TurnType == OMODE_DONE) {
            THIS_MODEL.TurnType = OMODE_INSTANT;
            THIS_MODEL.TurnStep = 0;
            THIS_MODEL.TurnSteps = 0;
            PC_INC(6);
            return 0;
        }
        end = FieldEventReadMemoryS16(2, 2);
        if (THIS_MODEL.TurnStep != 0 && end == THIS_MODEL.TurnEnd && THIS_MODEL.TurnType == GET_PARAM_U8(5) &&
            THIS_MODEL.TurnSteps == GET_PARAM_U8(4)) {
            return 1;
        }
        THIS_MODEL.TurnStart = THIS_MODEL.Dir;
        THIS_MODEL.TurnType = GET_PARAM_U8(5);
        THIS_MODEL.TurnSteps = GET_PARAM_U8(4);
        THIS_MODEL.TurnEnd = end;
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

        if (THIS_MODEL.TurnType == OMODE_DONE) {
            THIS_MODEL.TurnType = OMODE_INSTANT;
            THIS_MODEL.TurnStep = 0;
            THIS_MODEL.TurnSteps = 0;
            PC_INC(6);
            return 0;
        }
        if (THIS_MODEL.TurnStep == 0 || THIS_MODEL.TurnType != GET_PARAM_U8(5) ||
            THIS_MODEL.TurnSteps != GET_PARAM_U8(4)) {
            THIS_MODEL.TurnStart = THIS_MODEL.Dir;
            THIS_MODEL.TurnType = GET_PARAM_U8(5);
            THIS_MODEL.TurnSteps = GET_PARAM_U8(4);
            THIS_MODEL.TurnEnd = FieldEventReadMemoryU8(2, 2);
            switch (GET_PARAM_U8(3)) {
            case TURN_SHORTEST:
                diff = THIS_MODEL.TurnEnd - THIS_MODEL.TurnStart;
                if (diff < 0) {
                    diff = ~diff + 1;
                }
                if (diff >= 129) {
                    if (THIS_MODEL.TurnEnd > THIS_MODEL.TurnStart) {
                        THIS_MODEL.TurnEnd -= 256;
                        return 1;
                    }
                    THIS_MODEL.TurnEnd += 256;
                }
                break;
            case TURN_LEFT:
                if (THIS_MODEL.Dir < THIS_MODEL.TurnEnd) {
                    THIS_MODEL.TurnEnd -= 256;
                }
                break;
            case TURN_RIGHT:
                if (THIS_MODEL.TurnEnd < THIS_MODEL.Dir) {
                    THIS_MODEL.TurnEnd += 256;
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
        THIS_MODEL.Dir = FieldEventReadMemoryU8(2, 2);
        THIS_MODEL.TurnType = OMODE_INSTANT;
        THIS_MODEL.TurnStep = 0;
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
        THIS_MODEL.SolidRange = FieldEventReadMemoryU8(2, 2) * g_pFieldState->currentFieldScale / 512;
    }
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncSldr2(void) {
    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("sldR2", 3);
        }
        THIS_MODEL.SolidRange = FieldEventReadMemoryS16(2, 2) * g_pFieldState->currentFieldScale / 512;
    }
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncTalkr(void) {
    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("talkR", 2);
        }
        THIS_MODEL.TalkRange = FieldEventReadMemoryU8(2, 2) * g_pFieldState->currentFieldScale / 512;
    }
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncTlkr2(void) {
    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("tlkR2", 3);
        }
        THIS_MODEL.TalkRange = FieldEventReadMemoryS16(2, 2) * g_pFieldState->currentFieldScale / 512;
    }
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncMsped(void) {
    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("msped", 3);
        }
        THIS_MODEL.MoveSpeed = FieldEventReadMemoryS16(2, 2) * g_pFieldState->currentFieldScale / 512;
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
        g_pFieldEntity[modelId].animSpeed = speed;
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
        FieldEventWriteMemoryU8(2, 3, ENTITY_MODEL(entityId).Dir);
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
                FieldEventWriteMemoryU8(2, 3, ENTITY_MODEL(entityId).Dir);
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
        FieldEventWriteMemoryS16(2, 3, ENTITY_MODEL(entityId).PosI);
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
        FieldEventWriteMemoryS16(1, 3, FIXED_TO_S16(ENTITY_MODEL(entityId).PosX));
        FieldEventWriteMemoryS16(2, 4, FIXED_TO_S16(ENTITY_MODEL(entityId).PosY));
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
        FieldEventWriteMemoryS16(1, 4, FIXED_TO_S16(ENTITY_MODEL(entityId).PosX));
        FieldEventWriteMemoryS16(2, 5, FIXED_TO_S16(ENTITY_MODEL(entityId).PosY));
        FieldEventWriteMemoryS16(3, 6, FIXED_TO_S16(ENTITY_MODEL(entityId).PosZ));
        FieldEventWriteMemoryS16(4, 7, ENTITY_MODEL(entityId).PosI);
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
                FieldEventWriteMemoryS16(1, 4, FIXED_TO_S16(ENTITY_MODEL(entityId).PosX));
                FieldEventWriteMemoryS16(2, 5, FIXED_TO_S16(ENTITY_MODEL(entityId).PosY));
                FieldEventWriteMemoryS16(3, 6, FIXED_TO_S16(ENTITY_MODEL(entityId).PosZ));
                FieldEventWriteMemoryS16(4, 7, ENTITY_MODEL(entityId).PosI);
            }
        }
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
    u8 modelId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("visi", 1);
    }
    modelId = THIS_MODEL_ID;
    if (modelId != NO_MODEL) {
        g_pFieldEntity[modelId].visible = GET_PARAM_U8(1);
    }
    PC_INC(2);
    return 0;
}

/**
 * @brief Opcode 0x7E - **TLKON** - Set talkability
 *
 * Memory layout:
 *
 * | 0x7E | S |
 *
 * - const UByte S: Talk switch. 0 makes the model talkable, non-zero disables
 * talking to it.
 * @details
 * Sets whether the model bound to the entity currently running the script can
 * be talked to. Does nothing if the entity has no model attached.
 */
s32 OpcodeFuncTlkon(void) {
    u8 modelId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("tlkon", 1);
    }
    modelId = THIS_MODEL_ID;
    if (modelId != NO_MODEL) {
        g_pFieldEntity[modelId].TalkOff = GET_PARAM_U8(1);
    }
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncXyzi(void) {
    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("xyzi", 8);
        }
        THIS_MODEL.PosX = TO_FIXED(FieldEventReadMemoryS16(1, 3));
        THIS_MODEL.PosY = TO_FIXED(FieldEventReadMemoryS16(2, 5));
        THIS_MODEL.PosZ = TO_FIXED(FieldEventReadMemoryS16(3, 7));
        THIS_MODEL.PosI = FieldEventReadMemoryS16(4, 9);
    }
    PC_INC(11);
    return 1;
}

s32 OpcodeFuncXyz(void) {
    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("xyz", 8);
        }
        THIS_MODEL.PosX = TO_FIXED(FieldEventReadMemoryS16(1, 3));
        THIS_MODEL.PosY = TO_FIXED(FieldEventReadMemoryS16(2, 5));
        THIS_MODEL.PosZ = TO_FIXED(FieldEventReadMemoryS16(3, 7));
    }
    PC_INC(9);
    return 1;
}

s32 OpcodeFuncXyi(void) {
    if (THIS_MODEL_ID != NO_MODEL) {
        if (g_DebugLevel & DEBUG_ANY) {
            DebugPrintOpcode("xyi", 8);
        }
        THIS_MODEL.PosX = TO_FIXED(FieldEventReadMemoryS16(1, 3));
        THIS_MODEL.PosY = TO_FIXED(FieldEventReadMemoryS16(2, 5));
        THIS_MODEL.PosI = FieldEventReadMemoryS16(3, 7);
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
    if (FieldDialogAskUpdateStates(GET_PARAM_U8(2), GET_PARAM_U8(3), GET_PARAM_U8(4), GET_PARAM_U8(5), &selectedLine)) {
        FieldEventWriteMemoryU8(2, 6, selectedLine);
        g_pFieldState->characterLock = g_CharacterLock;
        PC_INC(7);
        return 0;
    }
    FieldEventWriteMemoryU8(2, 6, selectedLine);
    g_pFieldState->characterLock = 1;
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
    FieldWindowSetStateToClose(window);
    FieldDialogMessageUpdateStates(window, 0);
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
        FieldWindowSetStateToClose(window);
        FieldDialogMessageUpdateStates(window, 0);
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
    FieldDialogSetSize(GET_PARAM_U8(1), x, y, width, height);
    PC_INC(10);
    return 0;
}

s32 OpcodeFuncWrow(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wrow", 2);
    }
    FieldDialogSetWindowHeight(GET_PARAM_U8(1), (GET_PARAM_U8(2) * ROW_HEIGHT) | WINDOW_BORDER);
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncWmove(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wmove", 8);
    }
    FieldDialogMove(GET_PARAM_U8(1), (s16)PARAM_16(2), (s16)PARAM_16(4));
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
    if (FieldWindowSetStateToClose(GET_PARAM_U8(1)) != 0) {
        PC_INC(2);
        return 0;
    }
    return 1;
}

s32 OpcodeFuncWmode(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("wmode", 3);
    }
    FieldDialogSetStyleAndFlags(GET_PARAM_U8(1), GET_PARAM_U8(2), GET_PARAM_U8(3));
    PC_INC(4);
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
 * @brief Opcode 0x76 - **PLUS!** - Saturated Addition (8-bit)
 *
 * Memory layout:
 *
 * | 0x76 | D/S | Dest | Oper |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank
 * - const UByte Dest: The destination variable, to which the operand is added.
 * - const UByte Oper: The operand, added to the destination.
 * @details
 * Adds two numbers together and stores the result back into "Dest". The result
 * of the addition is capped at 255. If the Source Bank is 0 then the "Oper" is
 * added to the destination value. If the Source Bank is an 8 bit bank, then the
 * "Oper" is the address in that bank where the operand is.
 */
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
 * @brief Opcode 0x77 - **PLS2!** - Saturated Addition (16-bit)
 *
 * Memory layout:
 *
 * | 0x77 | D/S | Dest | Oper |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank
 * - const UByte Dest: The destination variable, to which the operand is added.
 * - const SWord Oper: The operand, added to the destination
 * @details
 * Adds two numbers together and stores the result back into "Dest" The result
 * of the addition is capped at 32767. The result is not capped at the negative
 * end, however (-32768), so adding two large negative numbers together will
 * still produce wrap-around. If the Source Bank is 0 then the "Oper" is added
 * to the destination value. If the Source Bank is an 16 bit bank, then the
 * "Oper" is the address in that bank where the operand is.
 */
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
 * @brief Opcode 0x78 - **MINS!** - Saturated Subtraction (8-bit)
 *
 * Memory layout:
 *
 * | 0x78 | D/S | Dest | Oper |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank
 * - const UByte Dest: The destination variable, to which the operand is
 * subtracted.
 * - const UByte Oper: The operand to be subtracted from the destination.
 * @details
 * Subtracts "Oper" from "Dest" and stores the result back into "Dest". The
 * result of the subtraction is capped at 0. If the Source Bank is 0 then the
 * "Oper" is subtracted from the destination value. If the Source Bank is an 8
 * bit bank, then the "Oper" is the address in that bank where the operand is.
 */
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

/**
 * @brief Opcode 0x88 - **MINS2** - Subtraction (16-bit)
 *
 * Memory layout:
 *
 * | 0x88 | D/S | Dest | Oper |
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
 * @brief Opcode 0x79 - **MNS2!** - Saturated Subtraction (16-bit)
 *
 * Memory layout:
 *
 * | 0x79 | D/S | Dest | Oper |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank
 * - const UByte Dest: The destination variable, to which the operand is
 * subtracted.
 * - const SWord Oper: The operand to be subtracted from the destination.
 * @details
 * Subtracts "Oper" from "Dest" and stores the result back into "Dest". The
 * result was meant to be capped at -32768, but the comparison lacks the sign:
 * every result up to 32767 becomes -32768. If the Source Bank is 0 then
 * the "Oper" is subtracted from the destination value. If the Source Bank is an
 * 16 bit bank, then the "Oper" is the address in that bank where the operand
 * is.
 */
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
 * result of the multiplication wraps around into the range of 0-255. If the Source Bank is 0 then
 * the value "Oper" is multiplied with the destination value. If the Source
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
 * result of the multiplication wraps around into the 16-bit range. If the Source Bank is 0 then
 * the value "Oper" is multiplied with the destination value. If the Source
 * Bank is a 16 bit bank, then the "Oper" is the address in that bank where the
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
 * - const UByte Dest: Contains the numerator of the division and receives the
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
 * - const UByte Dest: Contains the numerator of the division and receives the
 * quotient.
 * - const SWord Den: The denominator of the division.
 * @details
 * Divides "Dest" by "Den" and stores the result back into "Dest". The
 * result of the division is rounded towards zero to the nearest integer. If the
 * Source Bank is 0 then the "Den" is the denominator. If the Source Bank is an
 * 16 bit bank, then the "Den" is the address in that bank where the denominator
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
 * - const UByte Dest: Contains the numerator of the division and receives the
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
 * | 0x8E | D/S | Dest | Den |
 *
 * - const Bit[4] D: Destination bank
 * - const Bit[4] S: Source bank
 * - const UByte Dest: Contains the numerator of the division and receives the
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
 * @brief Opcode 0x7A - **INC!** - Saturated Increment (8-bit)
 *
 * Memory layout:
 *
 * | 0x7A | 0/D | Dest |
 *
 * - const Bit[4] D: Destination bank
 * - const UByte Dest: The destination address in the bank where the variable is
 * incremented.
 * @details
 * Increments the value in "Dest" by 1. The result is capped at 255.
 */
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
 * @brief Opcode  0x7B - **INC2!** - Saturated Increment (16-bit)
 *
 * Memory layout:
 *
 * | 0x7B | 0/D | Dest |
 *
 * - const UByte B: Destination bank.
 * - const UByte Dest: The destination address in the bank where the variable is
 * incremented.
 * @details
 * Increments the value in "Dest" by 1. The result is capped at
 * 32767.
 */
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
 * @brief Opcode 0x7C - **DEC!** - Saturated Decrement (8-bit)
 *
 * Memory layout:
 *
 * | 0x7C | 0/D | Dest |
 *
 * - const UByte B: Destination bank.
 * - const UByte Dest: The destination address in the bank where the variable is
 * decremented.
 * @details
 * Decreases the value in "Dest" by 1. The result is capped at 0.
 */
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
 * @brief Opcode 0x7D - **DEC2!** - Saturated Decrement (16-bit)
 *
 * Memory layout:
 *
 * | 0x7D | 0/D | Dest |
 *
 * - const Bit[4] D: Destination bank
 * - const UByte Dest: The destination address in the bank where the variable is
 * Decremented.
 * @details
 * Decreases the value in "Dest" by 1. The result was meant to be capped at
 * -32768, but the comparison lacks the sign: every result becomes -32768.
 */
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
    g_RandomTableIndex += g_RandomTableStep;
    FieldEventWriteMemoryU8(2, 2, g_RandomTable[g_RandomTableIndex]);
    PC_INC(3);
    return 0;
}

/**
 * @brief Opcode 0x7F - **RDMSD** - Seed Random Generator
 *
 * Memory layout:
 *
 * | 0x7F | B | S |
 *
 * - const UByte B: Bank in which the seed value is stored, or zero if S is
 * specified as a literal value.
 * - const UByte S: The seed, or its address.
 * @details
 * Seeds the random number generator used by RANDM. The lower four bits of the
 * arguments are used as the seed value by altering the offset used to take a
 * value from the table of pseudo-random numbers.
 */
s32 OpcodeFuncRdmsd(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("rdmsd", 2);
    }
    g_RandomTableStep = (FieldEventReadMemoryU8(2, 2) << 4) + 1;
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
    if (g_MovieLock) {
        PC_INC(2);
        return 0;
    }
    switch (g_pFieldState->eventCmd) {
    case EVTCMD_LOAD_MOVIE:
        switch (g_pFieldState->eventCmdState) {
        case EVTCMDST_ACTIVE:
            break;
        case EVTCMDST_DONE:
            g_pFieldState->eventCmd = EVTCMD_NONE;
            g_pFieldState->eventCmdState = EVTCMDST_IDLE;
            PC_INC(2);
            return 0;
        }
        break;
    case EVTCMD_NONE:
        g_pFieldState->eventCmd = EVTCMD_LOAD_MOVIE;
        g_pFieldState->eventCmdParam = GET_PARAM_U8(1);
        g_pFieldState->eventCmdState = EVTCMDST_IDLE;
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
    switch (g_pFieldState->eventCmd) {
    case EVTCMD_PLAY_MOVIE:
        switch (g_pFieldState->eventCmdState) {
        case EVTCMDST_ACTIVE:
            return 1;
        case EVTCMDST_DONE:
            g_pFieldState->eventCmd = EVTCMD_NONE;
            g_pFieldState->eventCmdState = EVTCMDST_IDLE;
            PC_INC(1);
            return 0;
        }
        break;
    case EVTCMD_ABORT_MOVIE:
        PC_INC(1);
        return 0;
    case EVTCMD_NONE:
        g_pFieldState->eventCmd = EVTCMD_PLAY_MOVIE;
        g_pFieldState->eventCmdState = EVTCMDST_IDLE;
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
    FieldEventWriteMemoryS16(2, 2, g_pFieldState->currentMovieFrame);
    PC_INC(3);
    return 0;
}

s32 OpcodeFuncMpjpo(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mpjpo", 0);
    }
    g_pFieldState->mapJumpDisabled = GET_PARAM_U8(1);
    PC_INC(2);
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

s32 OpcodeFuncScrlc(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("scrlc", 0);
    }
    g_pFieldState->cameraScrollMode = GET_PARAM_U8(4);
    g_pFieldState->cameraScrollTargetId = g_pFieldState->pcModelId;
    g_pFieldState->cameraScrollNumSteps = FieldEventReadMemoryS16(2, 2);
    g_pFieldState->cameraScrollState = SCRLST_INIT;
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
        g_pFieldState->cameraScrollMode = GET_PARAM_U8(5);
        g_pFieldState->cameraScrollTargetId = g_EntityToModel[entityId];
        g_pFieldState->cameraScrollNumSteps = FieldEventReadMemoryS16(2, 2);
        g_pFieldState->cameraScrollState = SCRLST_INIT;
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
    if (charId == CHAR_EMPTY) {
        entityId = NO_ENTITY;
    } else {
        entityId = g_CharIdToEntity[charId];
    }
    if (g_EntityToModel[entityId] != NO_MODEL) {
        g_pFieldState->cameraScrollMode = GET_PARAM_U8(5);
        g_pFieldState->cameraScrollTargetId = g_EntityToModel[entityId];
        g_pFieldState->cameraScrollNumSteps = FieldEventReadMemoryS16(2, 2);
        g_pFieldState->cameraScrollState = SCRLST_INIT;
    }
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
        switch (g_pFieldState->cameraScrollMode) {
        case SCRL_TO_ENTITY_INSTANT:
        case SCRL_TO_ENTITY_LINEAR:
        case SCRL_TO_ENTITY_SMOOTH:
            g_pFieldState->cameraScrollMode = SCRL_TO_ENTITY_INSTANT;
            break;
        case SCRL_TO_COORDS_LINEAR:
        case SCRL_TO_COORDS_SMOOTH:
            g_pFieldState->cameraScrollMode = SCRL_TO_COORDS_INSTANT;
            break;
        }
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
    if (blueDelta & 0x80) {
        blueDelta ^= 0xFF00;
    }
    if (greenDelta & 0x80) {
        greenDelta ^= 0xFF00;
    }
    if (redDelta & 0x80) {
        redDelta ^= 0xFF00;
    }
    count += start;
    for (i = start; i < count; i++) {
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
            if (blue >= 32) {
                blue = 31;
            }
            if (green >= 32) {
                green = 31;
            }
            if (red >= 32) {
                red = 31;
            }
            g_FieldPaletteBuffer[dst][i] = (blue << 10) | (green << 5) | red | (color & COLOR_STP);
            if (!g_FieldPaletteBuffer[dst][i]) {
                g_FieldPaletteBuffer[dst][i] = COLOR_STP;
            }
        }
    }
    PC_INC(11);
    return 0;
}

static void SetPcModel(void) {
    if (FIELD_PARTY(0) != CHAR_EMPTY && g_CharIdToEntity[FIELD_PARTY(0)] != NO_ENTITY &&
        g_EntityToModel[g_CharIdToEntity[FIELD_PARTY(0)]] != NO_MODEL) {
        g_pFieldState->pcModelId = g_EntityToModel[g_CharIdToEntity[FIELD_PARTY(0)]];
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
                THIS_MODEL.SolidOff = 1;
                THIS_MODEL.TalkOff = 1;
            } else {
                g_pFieldState->pcModelId = THIS_MODEL_ID;
            }

            PC_INC(2);
            return 0;
        }
    }

    g_CharIdToEntity[charId] = g_CurrentEntity;

    THIS_MODEL.visible = 0;
    THIS_MODEL.SolidOff = 1;
    THIS_MODEL.TalkOff = 1;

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
        newParty[i] = (&GET_PARAM_U8(1))[i];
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
// characters existing in both parties.
static void PartyFromBank2ToSave(s32 unused) {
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
// Does not use force freed slots.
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
        THIS_MODEL.SolidOff = GET_PARAM_U8(1);
    }
    PC_INC(2);
    return 0;
}

s32 OpcodeFuncVwoft(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("vwoft", 6);
    }
    if (!GET_PARAM_U8(6)) {
        g_pFieldState->viewOffset = FieldEventReadMemoryS16(1, 2);
        g_pFieldState->viewOffsetNumSteps = 0;
        g_pFieldState->viewOffsetCurrentStep = 0;
        g_pFieldState->viewOffsetMode = OMODE_INSTANT;
        g_pFieldState->viewOffsetStart = 0;
        g_pFieldState->viewOffsetTarget = 0;
        PC_INC(7);
        return 0;
    }
    g_pFieldState->viewOffsetStart = g_pFieldState->viewOffset;
    g_pFieldState->viewOffsetTarget = FieldEventReadMemoryS16(1, 2);
    g_pFieldState->viewOffsetNumSteps = FieldEventReadMemoryS16(2, 4);
    g_pFieldState->viewOffsetMode = GET_PARAM_U8(6);
    g_pFieldState->viewOffsetCurrentStep = 0;
    PC_INC(7);
    return 0;
}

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
        done2 = FieldEventJoinSet(g_CharIdToEntity[partyChar2], GET_PARAM_U8(1));
    } else {
        done2 = 1;
    }
    partyChar3 = FIELD_PARTY(2);
    if (partyChar3 != CHAR_EMPTY) {
        done3 = FieldEventJoinSet(g_CharIdToEntity[partyChar3], GET_PARAM_U8(1));
    } else {
        done3 = 1;
    }

    if (done2 && done3) {
        for (i = 0; i < NUM_PARTY; i++) {
            charId = FIELD_PARTY(i);
            if (charId == CHAR_EMPTY) {
                continue;
            }
            g_EntitySplitJoinState[g_CharIdToEntity[charId]] = SPLIT_JOIN_NONE;
            if (i == 0 && g_CharIdToEntity[charId] != NO_ENTITY) {
                g_pFieldEntity[g_EntityToModel[g_CharIdToEntity[charId]]].SolidOff = 0;
            }
        }
        g_pFieldState->characterLock = g_CharacterLock;
        g_EntityForSplitJoin = NO_ENTITY;
        PC_INC(2);
        return 0;
    }

    g_pFieldState->characterLock = 1;
    if (FIELD_PARTY(0) != CHAR_EMPTY) {
        pcEntity = g_CharIdToEntity[FIELD_PARTY(0)];
        if (pcEntity != NO_ENTITY) {
            g_EntitySplitJoinState[pcEntity] = SPLIT_JOIN_MOVE;
            ENTITY_MODEL(pcEntity).scriptedMoveMode = SMODE_NONE;
            ENTITY_MODEL(pcEntity).ActionState = ACTION_START;
            ENTITY_MODEL(pcEntity).SolidOff = 1;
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
        partyChar2 = FieldEventSplitSet(g_CharIdToEntity[partyChar2], FieldEventReadMemoryS16(1, 4),
                                        FieldEventReadMemoryS16(2, 6), FieldEventReadMemoryU8(3, 8), GET_PARAM_U8(14));
    }
    partyChar3 = FIELD_PARTY(2);
    if (partyChar3 == CHAR_EMPTY) {
        partyChar3 = 1;
    } else {
        partyChar3 =
            FieldEventSplitSet(g_CharIdToEntity[partyChar3], FieldEventReadMemoryS16(4, 9),
                               FieldEventReadMemoryS16(5, 11), FieldEventReadMemoryU8(6, 13), GET_PARAM_U8(14));
    }

    if (partyChar2 && partyChar3) {
        for (i = 0; i < NUM_PARTY; i++) {
            charId = FIELD_PARTY(i);
            if (charId == CHAR_EMPTY) {
                continue;
            }
            g_EntitySplitJoinState[g_CharIdToEntity[charId]] = SPLIT_JOIN_NONE;
            if (i == 0 && g_CharIdToEntity[charId] != NO_ENTITY) {
                g_pFieldEntity[g_EntityToModel[g_CharIdToEntity[charId]]].SolidOff = 0;
            }
        }
        g_pFieldState->characterLock = g_CharacterLock;
        g_EntityForSplitJoin = NO_ENTITY;
        PC_INC(15);
        return 0;
    }

    g_pFieldState->characterLock = 1;
    if (FIELD_PARTY(0) != CHAR_EMPTY) {
        pcEntity = g_CharIdToEntity[FIELD_PARTY(0)];
        if (pcEntity != NO_ENTITY) {
            g_EntitySplitJoinState[pcEntity] = SPLIT_JOIN_MOVE;
            ENTITY_MODEL(pcEntity).scriptedMoveMode = SMODE_NONE;
            ENTITY_MODEL(pcEntity).ActionState = ACTION_START;
            ENTITY_MODEL(pcEntity).SolidOff = 1;
        }
    }
    return 1;
}

static s32 FieldEventJoinSet(s16 entityId, s16 speed) {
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
        start.vx = FROM_FIXED(ENTITY_MODEL(entityId).PosX);
        start.vy = FROM_FIXED(ENTITY_MODEL(entityId).PosY);
        start.vz = FROM_FIXED(ENTITY_MODEL(entityId).PosZ);
        target.vx = FROM_FIXED(ENTITY_MODEL(pcEntity).PosX);
        target.vy = FROM_FIXED(ENTITY_MODEL(pcEntity).PosY);
        target.vz = FROM_FIXED(ENTITY_MODEL(pcEntity).PosZ);
        FieldEventSplitJoinSetTurn(entityId, ENTITY_MODEL(entityId).Dir,
                                   FieldEntityDirByVec(&start, &target, &distance));
        g_EntitySplitJoinState[entityId] = SPLIT_JOIN_TURN;
        break;
    case SPLIT_JOIN_MOVE:
        if (FieldEventSplitJoinEndMove(entityId)) {
            ENTITY_MODEL(entityId).SolidOff = 1;
            ENTITY_MODEL(entityId).TalkOff = 1;
            ENTITY_MODEL(entityId).visible = 0;
            g_EntitySplitJoinState[entityId] = SPLIT_JOIN_DONE;
            return 1;
        }
        break;
    case SPLIT_JOIN_TURN:
        if (FieldEventSplitJoinEndTurn(entityId)) {
            FieldEventSplitJoinSetMove(entityId, FROM_FIXED(ENTITY_MODEL(pcEntity).PosX),
                                       FROM_FIXED(ENTITY_MODEL(pcEntity).PosY), speed, 0);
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

static s32 FieldEventSplitSet(s16 entityId, s16 x, s16 y, u8 direction, s16 speed) {
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("split p1=", entityId, 2);
    }
    if (entityId == NO_ENTITY) {
        return 1;
    }

    switch (g_EntitySplitJoinState[entityId]) {
    case SPLIT_JOIN_NONE:
        FieldEventSplitJoinSetMove(entityId, x, y, speed, 1);
        g_EntitySplitJoinState[entityId] = SPLIT_JOIN_MOVE;
        break;
    case SPLIT_JOIN_MOVE:
        if (FieldEventSplitJoinEndMove(entityId)) {
            ENTITY_MODEL(entityId).SolidOff = 0;
            ENTITY_MODEL(entityId).TalkOff = 0;
            FieldEventSplitJoinSetTurn(entityId, ENTITY_MODEL(entityId).Dir, direction);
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

static void FieldEventSplitJoinSetMove(s16 entityId, s16 x, s16 y, s16 speed, s16 copyPcPos) {
    VECTOR start, target;
    s32 distance;
    FieldModel* model;
    s32 modelEntryId;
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
    ENTITY_MODEL(entityId).SolidOff = 1;
    ENTITY_MODEL(entityId).TalkOff = 1;
    if (copyPcPos) {
        ENTITY_MODEL(entityId).PosX = ENTITY_MODEL(pcEntity).PosX;
        ENTITY_MODEL(entityId).PosY = ENTITY_MODEL(pcEntity).PosY;
        ENTITY_MODEL(entityId).PosZ = ENTITY_MODEL(pcEntity).PosZ;
        ENTITY_MODEL(entityId).PosI = ENTITY_MODEL(pcEntity).PosI;
    }
    ENTITY_MODEL(entityId).ActionArg = 0;
    ENTITY_MODEL(entityId).DirLock = 0;
    ENTITY_MODEL(entityId).MoveEndX = TO_FIXED(x);
    ENTITY_MODEL(entityId).MoveEndY = TO_FIXED(y);
    g_SplitJoinOrigMoveSpeed[g_EntityToModel[entityId]] = ENTITY_MODEL(entityId).MoveSpeed;
    start.vx = FROM_FIXED(ENTITY_MODEL(entityId).PosX);
    start.vy = FROM_FIXED(ENTITY_MODEL(entityId).PosY);
    start.vz = FROM_FIXED(ENTITY_MODEL(entityId).PosZ);
    target.vx = x;
    target.vy = y;
    target.vz = FROM_FIXED(ENTITY_MODEL(entityId).PosZ);
    FieldEntityDirByVec(&start, &target, &distance);

    ENTITY_MODEL(entityId).MoveSpeed = (distance << 8) / speed;
    if (ENTITY_MODEL(entityId).MoveSpeed > 1536) {
        if (ENTITY_MODEL(entityId).activeAnimId != ANIM_RUN) {
            ENTITY_MODEL(entityId).activeAnimId = ANIM_RUN;
            ENTITY_MODEL(entityId).animSpeed = ANIM_SPEED_ONE;
            ENTITY_MODEL(entityId).animCurrentFrame = 0;

            modelEntryId = g_FieldModelLoaderData[g_EntityToModel[entityId]].modelEntryIndex;
            model = &g_FieldModelData->models[modelEntryId];
            anims = (FieldModelAnimation*)(model->modelData + model->animationOffset);
            ENTITY_MODEL(entityId).animLastFrame =
                anims[g_FieldEntity[g_EntityToModel[entityId]].activeAnimId].frameCount - 1;
        }
    } else if (ENTITY_MODEL(entityId).activeAnimId != ANIM_WALK) {
        ENTITY_MODEL(entityId).activeAnimId = ANIM_WALK;
        ENTITY_MODEL(entityId).animSpeed = ANIM_SPEED_ONE;
        ENTITY_MODEL(entityId).animCurrentFrame = 0;

        modelEntryId = g_FieldModelLoaderData[g_EntityToModel[entityId]].modelEntryIndex;
        model = &g_FieldModelData->models[modelEntryId];
        anims = (FieldModelAnimation*)(model->modelData + model->animationOffset);
        ENTITY_MODEL(entityId).animLastFrame =
            anims[g_FieldEntity[g_EntityToModel[entityId]].activeAnimId].frameCount - 1;
    }
    g_FieldModelAnimStatus[g_EntityToModel[entityId]] = ANIMSTATUS_SCRIPTED_LOOP;
    ENTITY_MODEL(entityId).scriptedMoveMode = SMODE_WALK;
    ENTITY_MODEL(entityId).ActionState = ACTION_START;
}

static s32 FieldEventSplitJoinEndMove(s16 entityId) {
    if (ENTITY_MODEL(entityId).ActionState != ACTION_DONE) {
        return 0;
    }
    if (g_DebugLevel & DEBUG_ANY) {
        FieldDebugPrintValue("end move", 0, 0);
    }
    ENTITY_MODEL(entityId).scriptedMoveMode = SMODE_NONE;
    ENTITY_MODEL(entityId).ActionState = ACTION_START;
    g_FieldModelAnimStatus[g_EntityToModel[entityId]] = ANIMSTATUS_DEFAULT_LOOP;
    ENTITY_MODEL(entityId).MoveSpeed = g_SplitJoinOrigMoveSpeed[g_EntityToModel[entityId]];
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
    ENTITY_MODEL(entityId).TurnStart = startDirection;
    ENTITY_MODEL(entityId).TurnType = OMODE_SMOOTH;
    ENTITY_MODEL(entityId).TurnStep = 0;
    ENTITY_MODEL(entityId).TurnSteps = 16;
    ENTITY_MODEL(entityId).TurnEnd = endDirection;
    end = ENTITY_MODEL(entityId).TurnEnd;
    start = ENTITY_MODEL(entityId).TurnStart;
    diff = end - start;
    if (diff < 0) {
        diff = ~diff + 1;
    }
    if (diff > FULL_TURN / 2) {
        if (end > start) {
            ENTITY_MODEL(entityId).TurnEnd = end - FULL_TURN;
        } else {
            ENTITY_MODEL(entityId).TurnEnd = end + FULL_TURN;
        }
    }
}

static s32 FieldEventSplitJoinEndTurn(s16 entityId) {
    if (g_EntityToModel[entityId] == NO_MODEL) {
        return 1;
    }
    if (ENTITY_MODEL(entityId).TurnType == OMODE_DONE) {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("end turn", 0, 0);
        }
        ENTITY_MODEL(entityId).TurnType = OMODE_INSTANT;
        ENTITY_MODEL(entityId).TurnStep = 0;
        ENTITY_MODEL(entityId).TurnSteps = 0;
        return 1;
    }
    return 0;
}

s32 OpcodeFuncFade(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("fade", 8);
    }
    g_pFieldState->fadeType = GET_PARAM_U8(7);
    switch (g_pFieldState->fadeType) {
    case FFT_INSTANT:
        break;
    case FFT_INV4_TO_FIELD_SUB:
    case FFT_STANDARD_TO_FIELD_ADD:
    case FFT_INSTANT_INV1_SUB_HOLD_FIELD:
    case FFT_INSTANT_STANDARD_ADD_HOLD_FIELD:
        g_pFieldState->fadeAdjust = GET_PARAM_U8(8) + 1;
        break;
    case FFT_FIELD_TO_INV4_SUB:
    case FFT_FIELD_TO_STANDARD_ADD:
    case FFT_INSTANT_INV1_SUB_HOLD_COLOR:
    case FFT_INSTANT_STANDARD_ADD_HOLD_COLOR:
        g_pFieldState->fadeAdjust = GET_PARAM_U8(8);
        break;
    }
    g_pFieldState->fadeSpeed = GET_PARAM_U8(6);
    g_pFieldState->fadeRed = FieldEventReadMemoryU8(1, 3);
    g_pFieldState->fadeGreen = FieldEventReadMemoryU8(2, 4);
    g_pFieldState->fadeBlue = FieldEventReadMemoryU8(4, 5);
    PC_INC(9);
    return 0;
}

s32 OpcodeFuncNfade(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("nfade", 8);
    }
    g_pFieldState->fadeType = GET_PARAM_U8(3);
    g_pFieldState->nFadeRedTarget = FieldEventReadMemoryU8(1, 4);
    g_pFieldState->nFadeGreenTarget = FieldEventReadMemoryU8(2, 5);
    g_pFieldState->nFadeBlueTarget = FieldEventReadMemoryU8(3, 6);
    g_pFieldState->fadeAdjust = 0;
    g_pFieldState->fadeSpeed = FieldEventReadMemoryS16(4, 7);
    PC_INC(9);
    return 0;
}

s32 OpcodeFuncFadew(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("fadew", 0);
    }
    switch (g_pFieldState->fadeType) {
    case FFT_INSTANT:
    case FFT_INSTANT_BLACK:
        PC_INC(1);
        return 0;
    case FFT_INV4_TO_FIELD_SUB:
    case FFT_STANDARD_TO_FIELD_ADD:
    case FFT_INSTANT_INV1_SUB_HOLD_FIELD:
    case FFT_INSTANT_STANDARD_ADD_HOLD_FIELD:
        if (g_pFieldState->fadeAdjust == 0) {
            PC_INC(1);
            return 0;
        }
        return 1;
    case FFT_FIELD_TO_INV4_SUB:
    case FFT_FIELD_TO_STANDARD_ADD:
    case FFT_INSTANT_INV1_SUB_HOLD_COLOR:
    case FFT_INSTANT_STANDARD_ADD_HOLD_COLOR:
        if (g_pFieldState->fadeAdjust >= 255) {
            PC_INC(1);
            return 0;
        }
        return 1;
    }

    if (g_pFieldState->fadeAdjust == g_pFieldState->fadeSpeed) {
        PC_INC(1);
        return 0;
    }
    return 1;
}

s32 OpcodeFuncIdlck(void) {
    s16 lockId;
    s16 byteIndex;
    s16 bitIndex;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("idlck", 3);
    }
    GET_PARAM_16(lockId, 1);
    byteIndex = lockId / 8;
    bitIndex = lockId % 8;
    if (GET_PARAM_U8(3)) {
        g_pFieldState->blockedAccesses[byteIndex] |= 1 << bitIndex;
    } else {
        g_pFieldState->blockedAccesses[byteIndex] &= ~(1 << bitIndex);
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
    FieldEventWriteMemoryS16(2, 2, g_pFieldState->prevFieldId);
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
        g_pFieldState->shakeX.enabled = 1;
        g_pFieldState->shakeX.amplitude = FieldEventReadMemoryU8(1, 4);
        g_pFieldState->shakeX.numStepsPerSegment = FieldEventReadMemoryU8(2, 5);
    } else {
        g_pFieldState->shakeX.enabled = 0;
    }
    if (axisMask & SHAKE_Y) {
        g_pFieldState->shakeY.enabled = 1;
        g_pFieldState->shakeY.amplitude = FieldEventReadMemoryU8(3, 6);
        g_pFieldState->shakeY.numStepsPerSegment = FieldEventReadMemoryU8(4, 7);
    } else {
        g_pFieldState->shakeY.enabled = 0;
    }
    PC_INC(8);
    return 0;
}

s32 OpcodeFuncStitm(void) {
    u16 item;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("stitm", 4);
    }
    item = FieldEventReadMemoryU8(2, 4) << 9;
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
    item = FieldEventReadMemoryU8(2, 4) << 9;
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
    if (item == ITEM_EMPTY) {
        item = 0;
    }
    FieldEventWriteMemoryU8(2, 4, ITEM_COUNT(item));
    PC_INC(5);
    return 0;
}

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
        for (i = 0; i < 512; i++) {
            SysMenuRemoveItem(ITEM_ENTRY(MAX_INVENTORY_STACK, (u16)i));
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
        SystemMessageSetCharName(GET_PARAM_U8(2), GET_PARAM_U8(3));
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
        for (i = 0; i < 512; i++) {
            SysMenuAddItem(ITEM_ENTRY(MAX_INVENTORY_STACK, (u16)i));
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
            bankOffset += 256;
        case BANK4_8:
            bankOffset += 256;
        case BANK3_8:
            bankOffset += 256;
        case BANK2_8:
            bankOffset += 256;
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

s32 OpcodeFuncBgscr(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("bgscr", 8);
    }
    switch (GET_PARAM_U8(2)) {
    case 2:
        g_pFieldState->layer2ScrollXSpeed = FieldEventReadMemoryS16(1, 3);
        g_pFieldState->layer2ScrollYSpeed = FieldEventReadMemoryS16(2, 5);
        break;
    case 3:
        g_pFieldState->layer3ScrollXSpeed = FieldEventReadMemoryS16(1, 3);
        g_pFieldState->layer3ScrollYSpeed = FieldEventReadMemoryS16(2, 5);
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
        g_pFieldState->layer2Depth = FieldEventReadMemoryS16(1, 3);
        break;
    case 3:
        g_pFieldState->layer3Depth = FieldEventReadMemoryS16(1, 3);
        break;
    default:
        break;
    }

    PC_INC(5);
    return 0;
}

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
        FieldDebugPrintValue("evt cmd=", g_pFieldState->eventCmd, 2);
    }

    wait = 1; // the script stays here until the menu is closed. The code of JP_INT needs the variable.
    if (g_pFieldState->eventCmd == EVTCMD_NONE) {
        g_pFieldState->eventCmd = GET_PARAM_U8(2);
        g_pFieldState->eventCmdParam = FieldEventReadMemoryU8(2, 3);
        g_pFieldState->eventCmdState = EVTCMDST_IDLE;
        g_FieldEventReinit = 1;
        if (g_pFieldState->eventCmd == EVTCMD_PARTY_MENU && g_pFieldState->eventCmdParam == 0) {
            PC_INC(4);
        }
        return wait;
    }

    if (g_pFieldState->eventCmd == GET_PARAM_U8(2)) {
        if (g_DebugLevel & DEBUG_ANY) {
            FieldDebugPrintValue("evt result=", g_pFieldState->eventCmdState, 1);
        }
        if (g_pFieldState->eventCmdState == EVTCMDST_DONE) {
            PC_INC(4);
            g_pFieldState->eventCmd = EVTCMD_NONE;
            g_pFieldState->eventCmdState = EVTCMDST_IDLE;
            PartyFromSaveToBank2();
            return 0;
        }
    } else if (GET_PARAM_U8(2) == EVTCMD_ABORT_MOVIE && g_pFieldState->eventCmd == EVTCMD_PLAY_MOVIE) {
        g_pFieldState->eventCmd = GET_PARAM_U8(2);
        g_pFieldState->eventCmdState = EVTCMDST_IDLE;
    }
    return wait;
}

s32 OpcodeFuncMenu2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("menu", 1);
    }
    g_pFieldState->menuDisabled = GET_PARAM_U8(1);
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

/**
 * @brief Opcode 0xD4 - **SIN** - sine
 *
 * Memory layout:
 *
 * | 0xD4 | B1 / B2 | B3 / B4 | A | M | S | D |
 *
 * - const Bit[4] B1: Bank of the angle, or zero if A is a literal value.
 * - const Bit[4] B2: Bank of the multiplicand, or zero if M is a literal value.
 * - const Bit[4] B3: Bank of the addend, or zero if S is a literal value.
 * - const Bit[4] B4: Destination bank.
 * - const UShort A: Angle, 4096 to the full turn, or its address.
 * - const SShort M: Multiplicand, or its address.
 * - const SShort S: Addend, or its address.
 * - const UByte D: Destination address.
 * @details
 * Destination = (SIN(angle) * multiplicand + addition) / 4096.
 */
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

/**
 * @brief Opcode 0xD5 - **COS** - cosine
 *
 * Memory layout:
 *
 * | 0xD5 | B1 / B2 | B3 / B4 | A | M | S | D |
 *
 * - const Bit[4] B1: Bank of the angle, or zero if A is a literal value.
 * - const Bit[4] B2: Bank of the multiplicand, or zero if M is a literal value.
 * - const Bit[4] B3: Bank of the addend, or zero if S is a literal value.
 * - const Bit[4] B4: Destination bank.
 * - const UShort A: Angle, 4096 to the full turn, or its address.
 * - const SShort M: Multiplicand, or its address.
 * - const SShort S: Addend, or its address.
 * - const UByte D: Destination address.
 * @details
 * Destination = (COS(angle) * multiplicand + addition) / 4096.
 */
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
        SystemMenuAddHpByPartyId(i, MAX_HP);
        SystemMenuAddMpByPartyId(i, MAX_MP);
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
        SystemMenuAddHpByPartyId(i, MAX_HP);
        SystemMenuAddMpByPartyId(i, MAX_MP);
    }
    PC_INC(1);
    return 0;
}

s32 OpcodeFuncMpPlus(void) {
    s32 partyId;
    s32 i;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mp+", 4);
    }
    SystemRefreshParty();
    partyId = GET_PARAM_U8(2);
    if (FIELD_PARTY(partyId) != CHAR_EMPTY) {
        partyId = FIELD_PARTY(partyId); // from here on the character; a second variable gives other registers
        for (i = 0; i < NUM_PARTY; i++) {
            if (Savemap.partyID[i] == partyId) {
                SystemMenuAddMpByPartyId(i, FieldEventReadMemoryS16(2, 3));
            }
        }
    }
    PC_INC(5);
    return 0;
}

s32 OpcodeFuncMpMinus(void) {
    s32 partyId;
    s32 i;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("mp-", 4);
    }
    SystemRefreshParty();
    partyId = GET_PARAM_U8(2);
    if (FIELD_PARTY(partyId) != CHAR_EMPTY) {
        partyId = FIELD_PARTY(partyId); // from here on the character; a second variable gives other registers
        for (i = 0; i < NUM_PARTY; i++) {
            if (Savemap.partyID[i] == partyId) {
                SystemMenuRemoveMpByPartyId(i, FieldEventReadMemoryS16(2, 3));
            }
        }
    }
    PC_INC(5);
    return 0;
}

s32 OpcodeFuncHpPlus(void) {
    s32 partyId;
    s32 i;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("hp+", 4);
    }
    SystemRefreshParty();
    partyId = GET_PARAM_U8(2);
    if (FIELD_PARTY(partyId) != CHAR_EMPTY) {
        partyId = FIELD_PARTY(partyId); // from here on the character; a second variable gives other registers
        for (i = 0; i < NUM_PARTY; i++) {
            if (Savemap.partyID[i] == partyId) {
                SystemMenuAddHpByPartyId(i, FieldEventReadMemoryS16(2, 3));
            }
        }
    }
    PC_INC(5);
    return 0;
}

s32 OpcodeFuncHpMinus(void) {
    s32 partyId;
    s32 i;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("hp-", 4);
    }
    SystemRefreshParty();
    partyId = GET_PARAM_U8(2);
    if (FIELD_PARTY(partyId) != CHAR_EMPTY) {
        partyId = FIELD_PARTY(partyId); // from here on the character; a second variable gives other registers
        for (i = 0; i < NUM_PARTY; i++) {
            if (Savemap.partyID[i] == partyId) {
                SystemMenuRemoveHpByPartyId(i, FieldEventReadMemoryS16(2, 3));
            }
        }
    }
    PC_INC(5);
    return 0;
}

/**
 * @brief Opcode 0x39 - **GOLD+** - Gold Up
 *
 * Memory layout:
 *
 * | 0x39 | B1 / B2 | A1 | A2 |
 *
 * - const Bit[4] B1: Bank of the low half, or zero if A1 is a literal value.
 * - const Bit[4] B2: Bank of the high half, or zero if A2 is a literal value.
 * - const UShort A1: Low half of the amount, or its address.
 * - const UShort A2: High half of the amount, or its address.
 * @details
 * Increases the amount of gil by a constant amount, or by an amount found in
 * memory. The total gil is capped above by 0xFFFFFFFF;
 * attempts to increment further will fail.
 */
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

/**
 * @brief Opcode 0x3A - **GOLD-** - Gold Down
 *
 * Memory layout:
 *
 * | 0x3A | B1 / B2 | A1 | A2 |
 *
 * - const Bit[4] B1: Bank of the low half, or zero if A1 is a literal value.
 * - const Bit[4] B2: Bank of the high half, or zero if A2 is a literal value.
 * - const UShort A1: Low half of the amount, or its address.
 * - const UShort A2: High half of the amount, or its address.
 * @details
 * Decreases the amount of gil by a constant amount, or by an amount found in
 * memory. The total gil is capped below by 0; attempts
 * to decrement further will fail.
 */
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

/**
 * @brief Opcode 0x3B - **CHGLD** - Change Gold
 *
 * Memory layout:
 *
 * | 0x3B | B1 / B2 | A1 | A2 |
 *
 * - const Bit[4] B1: Destination bank 1.
 * - const Bit[4] B2: Destination bank 2.
 * - const UByte A1: Destination address 1.
 * - const UByte A2: Destination address 2.
 * @details
 * Copies the amount of gil the party has into the destination addresses.
 * As the gil amount is a four-byte value, the arguments require two destination
 * addresses to place two two-byte values into. Address 1 takes the lower two
 * bytes of the gil amount, while address 2 takes the higher two bytes.
 */
s32 OpcodeFuncChgld(void) {
    u32 partyGold;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("chgld", 3);
    }
    partyGold = SystemMenuGetPartyGold();
    FieldEventWriteMemoryS16(1, 2, (u16)partyGold);
    FieldEventWriteMemoryS16(2, 3, (u16)(partyGold >> 16));
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncChmph(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("chmph", 3);
    }
    FieldEventWriteMemoryS16(1, 2, (s16)g_AkaoBgmLanes->measureNumber);
    FieldEventWriteMemoryU8(2, 3, g_AkaoBgmLanes->beatCur);
    PC_INC(4);
    return 0;
}

s32 OpcodeFuncChmst(void) {
    u8 mask;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("chmst", 2);
    }
    mask = g_AkaoBgmLanes[0].activeMask != 0; // CHMST_MUSIC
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
    value = FieldEventReadMemoryS16(1, 3);
    value |= FieldEventReadMemoryS16(2, 5) << 16;
    g_WindowData[window].numDisplayValue = value;
    g_WindowData[window].numDisplayLength = GET_PARAM_U8(7);

    PC_INC(8);
    return 0;
}

s32 OpcodeFuncBtlmd(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("btlmd", 2);
    }

    g_pFieldState->battleParamsMode = GET_PARAM_U8(1);
    g_pFieldState->defeatAllowed = GET_PARAM_U8(2);

    PC_INC(3);
    return 0;
}

s32 OpcodeFuncBtmd2(void) {
    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("btmd2", 2);
    }

    GET_PARAM_16(g_pFieldState->battleParamsMode, 1);
    GET_PARAM_16(g_pFieldState->defeatAllowed, 3); // the high byte is lost: the field has only 8 bits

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

    g_pFieldState->encounterTableId = GET_PARAM_U8(1);

    PC_INC(2);
    return 0;
}

s32 OpcodeFuncBlink(void) {
    u8 modelId;

    if (g_DebugLevel & DEBUG_ANY) {
        DebugPrintOpcode("blink", 8);
    }

    modelId = THIS_MODEL_ID;
    if (modelId != NO_MODEL) {
        g_pFieldEntity[modelId].blinkOff = GET_PARAM_U8(1);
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
        THIS_MODEL.KawaiOp0 = 0;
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
