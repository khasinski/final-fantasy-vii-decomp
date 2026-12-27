#ifndef GAME_H
#define GAME_H

#include <common.h>
#include <libgte.h>
#include <libgpu.h>
#include "item.h"
#include "sfx.h"
#include "bgm.h"
#include "akao.h"

#define NUM_PARTY 3
#define NUM_CHARACTERS 9
#define NUM_BATTLE_COMMANDS 16
#define NUM_MAGICS 63
#define NUM_MAGICS_ALL (NUM_MAGICS + NUM_SUMMONS + NUM_ENEMY_SKILLS)
#define NUM_SUMMONS 20
#define NUM_ENEMY_SKILLS 24
#define NUM_LIMITS 39
#define MAX_INVENTORY_COUNT 512
#define MAX_INVENTORY_STACK 99
#define ITEM_NONE 0xFFFF

// Index ranges for spells, summons and enemy skills. The same layout is used by
// enabledMagic[] slots and by attack ids. Ends are exclusive (start + count).
// Useful because these are stored in one long list in the kernel, and code often
// requires operating on specific subregions of this list.
#define MAGIC_START 0
#define MAGIC_END (MAGIC_START + NUM_MAGICS)
#define SUMMON_START MAGIC_END
#define SUMMON_END (SUMMON_START + NUM_SUMMONS)
#define ENEMY_SKILL_START SUMMON_END
#define ENEMY_SKILL_END (ENEMY_SKILL_START + NUM_ENEMY_SKILLS)
#define LIMIT_START ENEMY_SKILL_END
#define LIMIT_END (LIMIT_START + NUM_LIMITS)
#define ENEMY_ATTACK_START LIMIT_END

// The buttons of a pad during a battle
typedef struct {
    u16 keys;
    u16 prev;
    u16 pressed;
    u16 repeat;
} BattlePad;

extern BattlePad g_Pad1BattleKeys;

typedef enum Lba {
#include "lba.inc"
} Lba;

// Files of the BATTLE directory, in the order of g_YamadaTable
typedef enum {
    BATTLE_BATTLE,
    BATTLE_KERNEL,
    BATTLE_WINDOW,
    BATTLE_SAVEDATA,
    BATTLE_BROM,
    BATTLE_TITLE,
    YAMADA_FILE_NUM,
} YamadaFile;

typedef struct {
    s32 loc; // disk sector where the file can be found
    s32 len; // file size in bytes
} Yamada;

typedef enum {
    GAMESTATE_NONE = 0, // the game has just started
    GAMESTATE_FIELD = 1,
    GAMESTATE_BATTLE = 2,
    GAMESTATE_BROM = 4, // handled like a battle
} GameState;

enum PadButtons {
    PAD_NONE = 0x0000,
    PAD_L2 = 0x0001,
    PAD_R2 = 0x0002,
    PAD_L1 = 0x0004,
    PAD_R1 = 0x0008,
    PAD_TRIANGLE = 0x0010,
    PAD_CIRCLE = 0x0020,
    PAD_CROSS = 0x0040,
    PAD_SQUARE = 0x0080,
    PAD_SELECT = 0x0100,
    PAD_L3 = 0x0200,
    PAD_R3 = 0x0400,
    PAD_START = 0x0800,
    PAD_UP = 0x1000,
    PAD_RIGHT = 0x2000,
    PAD_DOWN = 0x4000,
    PAD_LEFT = 0x8000,
};

typedef enum {
    STRING_MAGIC,
    STRING_SUMMON,
    STRING_ENEMY_SKILL,
    STRING_LIMIT,
    STRING_ITEM,
    STRING_COMMAND,
    STRING_SUMMON_ATTACK,
    STRING_ENEMY, // by slot in the formation
    STRING_BATTLE_MESSAGE,
    STRING_ENEMY_ATTACK,
    // SysKernGetString does not know the rest
    STRING_WEAPON,
    STRING_ARMOR,
    STRING_ACCESSORY,
    STRING_MATERIA,
    STRING_KEY_ITEM,
} StringType;

// Screen-space geometry of a menu window. Same layout as RECT, but these are
// window coordinates rather than a VRAM region, so they never reach libgpu.
typedef struct {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} MenuRect;

typedef struct {
    s16 id;
    s16 quantity;
    u16 taken; // picked on the results screen
} BattleItemReward;

typedef struct {
    s32 xpNextLevel;
    s32 xp;
    s16 levelProgressBar;
} CharacterLevelData;

typedef enum {
    CHAR_CLOUD = 0,
    CHAR_BARRET = 1,
    CHAR_TIFA = 2,
    CHAR_AERITH = 3,
    CHAR_EMPTY = 0xFF,
} CharacterId;

typedef union {
    void* poly;
    POLY_FT4* ft4;
    POLY_F4* polyf4;
    POLY_G4* polyg4;
    POLY_GT4* polygt4;
    SPRT* sprt;
    SPRT_8* sprt8;
    TILE* tile;
    TILE_1* tile1;
    BLK_FILL* blk_fill;
    LINE_F2* linef2;
    LINE_F4* linef4;
    DR_MODE* dr_mode;
    DR_AREA* dr_area;
    DR_ENV* dr_env;
} Gpu;

// Frame header of a streamed movie, laid out like libcd's StHEADER.
typedef struct {
    u16 id;
    u16 type;
    u16 secCount;
    u16 nSectors;
    u32 frameCount;
    u32 frameSize;
    u16 width;
    u16 height;
    u32 dummy1;
    u32 dummy2;
} MovieFrameHeader;

typedef enum {
    EVTCMD_NONE,
    EVTCMD_FIELD_MAP_CHANGE,
    EVTCMD_ENTERING_BATTLE,
    EVTCMD_LOAD_MOVIE,
    EVTCMD_PLAY_MOVIE,
    EVTCMD_GAME_OVER,
} FieldEventCmd;

typedef enum {
    SCRL_OFF,
    // Scroll to center camera on given entity's 3D model. This version ignores the three.
    // Immediately sets camera to target coordinates.
    SCRL_TO_ENTITY_INSTANT,
    // Constant movement speed determined by number of steps.
    SCRL_TO_ENTITY_LINEAR,
    // Uses a precalculated sine table for a smoother start and stop.
    SCRL_TO_ENTITY_SMOOTH,
    // Scroll to center camera on given coordinates.
    SCRL_TO_COORDS_INSTANT,
    SCRL_TO_COORDS_LINEAR,
    SCRL_TO_COORDS_SMOOTH,
} ScrollMode;

typedef enum {
    SCRLST_INIT,
    SCRLST_ACTIVE,
    SCRLST_DONE,
} ScrollState;

typedef enum {
    EVTCMDST_IDLE,
    EVTCMDST_ACTIVE,
    EVTCMDST_DONE,
} EventCmdState;

typedef enum {
    WSTYLE_NORMAL,
    WSTYLE_BACKGROUND_BORDER_OFF,
    WSTYLE_TRANS_BACKGROUND,
} WindowStyle;

typedef enum {
    WSTATE_INIT,
    WSTATE_SHOW,
    WSTATE_TXT,
    WSTATE_PAUSE_TXT,
    WSTATE_WAIT_ROW,
    WSTATE_CLOSE,
    WSTATE_TXT_DONE,
    WSTATE_CLOSING,
    WSTATE_SCROLL_ROW,
    WSTATE_INIT_NEXT,
    WSTATE_RESERVED,
    WSTATE_PAUSE_TXT_SCROLL_UNTIL_OK,
    WSTATE_SCROLL_TXT_WHILE_OK,
    WSTATE_PAUSE_TXT_UNTIL_OK,
    WSTATE_WAIT_NEXT_WINDOW,
} WindowState;

typedef struct {
    DR_MODE mode;
    TILE tile[2];
    s32 pad;
} FadePrims;

typedef enum {
    ANIMSTATUS_DEFAULT_LOOP,        // Loop and track the default animation.
    ANIMSTATUS_DEFAULT_HOLD,        // Like DEFAULT_LOOP but stop at the last frame.
    ANIMSTATUS_SCRIPTED_LOOP,       // Loop current requested animation without
                                    // re-tracking defaults.
    ANIMSTATUS_PLAY_ONCE_SYNC,      // Blocking one-shot.
    ANIMSTATUS_HOLD_FRAME,          // Play up to g_FieldModelAnimEndFrame and stay there.
    ANIMSTATUS_PLAY_RANGE_SYNC,     // Blocking one-shot up to g_FieldModelAnimEndFrame.
    ANIMSTATUS_PLAY_ONCE_SYNC_DONE, // Blocking one-shot finished, waiting for
                                    // script-side consumption.
} ModelAnimationStatus;

// MenuTable.scrolling
enum { SCROLL_NONE, SCROLL_UP, SCROLL_DOWN };

// MenuTable.wrapModeX and wrapModeY
enum {
    WRAP_NONE, // stop at the edge; vertically, scroll the list
    WRAP_SAME, // back to the other end of the same row or column
    WRAP_NEXT, // horizontally, go on in the row above or below; vertically like WRAP_SAME
};

typedef struct {
    s16 colOffset;       // Horizontal scroll offset (left visible column).
    s16 rowOffset;       // Vertical scroll offset (top visible row).
    s16 numTotalColumns; // Total columns in table.
    s16 numTotalRows;    // Total rows in table.
    s16 scrolling;       // Scroll animation: SCROLL_NONE, SCROLL_UP or SCROLL_DOWN.
    s8 column;           // Selected column index.
    s8 row;              // Selected row index.
    s8 numColumns;       // Visible columns per page.
    s8 numRowsPerPage;   // Visible rows per page.
    s8 scrollAnimX;      // Never set to anything but 0.
    s8 scrollAnimY;      // Frame of the vertical scroll animation, 0 or negative.
    s8 wrapModeX;        // What the cursor does at the left and right edge: WRAP_*.
    s8 wrapModeY;        // The same for the top and bottom edge.
} MenuTable;

typedef struct {
    /* 0x00 */ u8 char_id;
    /* 0x01 */ u8 level;
    /* 0x02 */ u8 pad0[4];
    /* 0x06 */ u8 dexterity;
    /* 0x07 */ u8 luck;
    /* 0x08 */ u8 pad1[6];
    /* 0x0E */ u8 status_flags; // SavedStatusFlags, inverted: a clear bit means yes
    /* 0x0F */ u8 limit_level;  // from 1
    /* 0x10 */ u8 limit_charge;
    /* 0x11 */ u8 pad2[3];
    /* 0x14 */ u8 name[32];
    /* 0x34 */ s16 hp;
    /* 0x36 */ s16 hp_max;
    /* 0x38 */ s16 mp;
    /* 0x3A */ s16 mp_max;
    /* 0x3C */ s32 exp;
} SavePartyMember; // size:0x40

typedef struct {
    /* 0x000 */ SavePartyMember party[NUM_CHARACTERS];
    /* 0x240 */ u8 partyID[4];
    /* 0x244 */ u16 inventory[MAX_INVENTORY_COUNT]; // count << 9 | item id
    /* 0x644 */ u8 pad[0x400];
    /* 0xA44 */ s32 gil;
} SaveWork; // size:0xA48

typedef struct {
    u8 id;
    u8 mpCost;
    u8 allAttacksLeft;
    u8 quadraAttacksLeft;
    u8 usesLeft; // of a summon
    u8 targetFlags;
    u8 menuOptionFlags;
} MagicRecord;

// Used with AttackData.cameraIDs[]
typedef enum {
    BATTLE_ATK_CAMERA_SINGLE,
    BATTLE_ATK_CAMERA_MULTI,
    NUM_BATTLE_ATK_CAMERAS,
} BattleAttackCameraIndex;

typedef struct {
    u8 id;
    u8 initialCursorAction;
    u8 targetFlags;
    u8 menuOptionFlags;
} ActiveCharCommandMenu;

// The character's three limit techniques, as indexes from LIMIT_START
typedef struct {
    u8 limitId[3];
    u8 targetFlags[3];
    u8 activeLimits; // how many of them there are
} BattleLimitData;

// Field names per the "Active Character Data" table of the later version, whose offsets differ:
// https://ff7-mods.github.io/ff7-flat-wiki/FF7/Battle/Battle_Mechanics.html
typedef struct {
    s16 hp;
    s16 maxHp;
    s16 mp;
    s16 maxMp;
    u16 atbGauge;
    u16 limitGauge;
    s16 barrierGauge;
    s16 mBarrierGauge;
    s16 limitLevel;
    s16 numCommandColumns;
    s16 reserved;
    ActiveCharCommandMenu commandMenu[NUM_BATTLE_COMMANDS];
    u8 pad0[0x20];
    BattleLimitData limits;
    u8 pad1;
    MagicRecord enabledMagic[NUM_MAGICS_ALL];
} ActiveCharacterData;

typedef struct {
    s16 left;
    s16 top;
    s16 right;
    s16 bottom;
} FieldCameraRange;

typedef struct {
    s16 kawaiState;
    u16 kawaiOp0;
    u8* kawaiParams;
    u8 blinkOff;
    u8 blinkTimer;
    u8 KawaiB;
    u8 KawaiC;
    s32 posX;
    s32 posY;
    s32 posZ;
    s32 moveStartX;
    s32 moveStartY;
    s32 moveStartZ;
    u8 pad0[8];
    s32 jumpSpeed; // 0x2C - vertical speed at the start of a jump
    u8 moveSteps;
    u8 moveStep;
    u8 pad1;
    u8 moveDirAdd; // 0x33 - turns the controls to the camera
    u8 moveDir;
    u8 pad2[5];
    u8 dir;
    u8 pad3[5];
    u8 entityId; // 0x40 - entity model is attached to
    u8 visible;
    u8 scriptedMoveMode; // 0x42 - enum ScriptedMoveMode
    u8 activeAnimId;
    u8 animSpeed;
    u8 pad4;
    s16 animCurrentFrame;
    s16 animLastFrame;
    u16 charId; // 0x4A - operand of CHAR, never read
    s16 actionArg;
    s16 actionState;
    u16 solidRange;
    u16 moveSpeed; // 256 = 1 unit per frame
    u16 posI;
    u16 moveEndI;
    s32 moveEndX;
    s32 moveEndY;
    s32 moveEndZ;
} FieldEntity;

typedef struct {
    u8 renderBuffer;
    u8 eventCmd;
    s16 eventCmdParam;
    s16 pcPosX;
    s16 pcPosY;
    s16 pcPosZ;
    s16 cameraScrollTargetX;
    s16 cameraScrollTargetY;
    s16 cameraScrollTargetZ;
    u8 pad0;
    u8 cameraScrollMode;
    u8 cameraScrollTargetId;
    u8 cameraScrollState;
    u16 cameraScrollNumSteps;
    u16 pcPosI;
    s16 pcDirection;
    s16 eventCmdState;
    s16 modelCount;
    s16 pcModelId;
    u8 characterLock;
    u8 suspendWalkAndAnim;
    u8 menuDisabled;
    u8 reserved;
    u8 battlesDisabled;
    u8 mapJumpDisabled;
    u8 scrloSet;
    u8 mapDisplayDisabled;
    u8 movieCamDisabled;
    u8 pad1[3];
    u32 activeKeys;
    u32 activeKeysPrev;
    u32 pressedKeys;
    u32 releasedKeys;
    s16 currentMovieFrame;
    u8 backgroundGroupStates[64];
} FieldState;

typedef struct {
    u8 eventDataVersion;
    u8 eventVersion;
    u8 numEntities;
    u8 numModels;
    u16 stringOffset; // Offset to strings
    u16 numExtras;    // Akao and tutorials
    char author[8];
    char name[8];
    /*
    char entityNames[numEntities][8];
    u32 extras[numExtras]; // Offsets to akao/tutorial blocks
    u16 entityScripts[numEntities][16]; // Offsets to entity scripts
    */
} FieldScriptHeader; // size:Varies

typedef struct {
    MATRIX lookAt;
    DVECTOR offset;
    s16 zoom;
    u16 depthFrame; // movies: frame at which the picture changes its depth
} FieldCamera;

extern FieldCamera* g_MovieCamera;

typedef struct WindowData {
    u8* text;
    void* values[8]; // variables for the text; this version never shows them
    s16 x;
    s16 y;
    s16 width;
    s16 height;
    s16 currentWidth;
    s16 currentHeight;
    s16 textScrollY;
    s16 stringLength; // characters shown so far, in bytes
    s16 pad0;
    s16 isFull;       // no room for another row, set by SystemMenuDrawDialog
    s16 style;        // enum WindowStyle
    s16 state;        // enum WindowState
    s16 preventClose; // the button does not close the window, and the whole text comes at once
    s16 pad1;
} WindowData;

typedef struct {
    u16 opcode;
    u16 pad;
    u_long params[8];
} AkaoCmd;

extern volatile u8 g_BattlePaused;

extern Gpu g_BattlePolyPtr;

extern s32 g_MenuRenderBufferIndex;

extern OT_TYPE* g_CurrentOT;

#define MAX_ENTITIES 48 // in the scripts of a map
#define NUM_SCRIPT_PRIORITIES 8

extern u16 g_FieldWaitCounter[MAX_ENTITIES][NUM_SCRIPT_PRIORITIES];   // Used by WAIT opcode to pause script
extern u16 g_SavedFieldScriptPC[MAX_ENTITIES][NUM_SCRIPT_PRIORITIES]; // Program counters of paused scripts

extern u8 g_FieldScriptSyncWaitEntity[MAX_ENTITIES][NUM_SCRIPT_PRIORITIES];
extern u8 g_FieldDebugCurPage;
extern u8 g_DebugActorFlags;
extern u8 g_WindowCount;
extern u8 g_CurrentEntity; // entity owning the currently executing script

extern FieldEntity g_FieldEntity[];
extern u8 g_FieldModelAnimStatus[MAX_ENTITIES]; // enum ModelAnimationStatus, by entity id

extern u8 g_FieldMapVars[256]; // map-local memory bank for field scripts

extern u8* g_FieldText;

extern u8 g_EntityToModel[MAX_ENTITIES]; // entity id -> model id (0xFF: none)

extern u16 g_FieldScriptPC[MAX_ENTITIES];   // program counters for active entity scripts
extern u8 g_FieldModelAnimId[MAX_ENTITIES]; // default animation id (DFANM), by entity id

extern WindowData g_WindowData[4];

extern u8 g_FieldScriptSyncState[MAX_ENTITIES][NUM_SCRIPT_PRIORITIES]; // sync states of entity scripts per
                                                                       // priority level

extern u8 g_FieldEventReinit;
extern u16 g_FieldPaletteBuffer[64][16];

// g_VSyncRenderMode: what the VSync callback draws while a module loads
typedef enum {
    VSYNC_RENDER_NONE,
    VSYNC_RENDER_FIELD,
    VSYNC_RENDER_BATTLE,
    VSYNC_RENDER_SWIRL,
    VSYNC_RENDER_BATTLE_RESULT,
} VSyncRenderMode;

extern volatile s16 g_VSyncRenderMode;

// the command is reached through a pointer
extern AkaoCmd* g_AkaoCmdPtr;
#define g_AkaoCmd (*g_AkaoCmdPtr)
extern u8 g_FieldCurrentOpcode;

extern FieldEntity* g_FieldEntityPtr; // points to g_FieldEntity
extern u8 g_FieldModelCount;          // number of allocated field models
extern FieldScriptHeader* g_FieldScripts;
// The offsets in the file count bytes from its start
#define FIELD_SCRIPT_BYTES ((u8*)g_FieldScripts)
extern FieldState* g_FieldStatePtr; // points to g_FieldState
extern u8 g_DebugLevel;             // field debug related
extern u8 g_FieldDebugRedraw;

// PSXSDK funcs that its headers lack
SVECTOR* ApplyMatrixSV(MATRIX* m, SVECTOR* v0, SVECTOR* v1);
MATRIX* RotMatrixYXZ(SVECTOR* r, MATRIX* m);

void SystemError(char c, long n);

void SysLoadUncompressImg(u8* tim);
void SysGzipSetDataBlock(u8* bin);
u16 SysGzipGetType(void);
u32 SysGzipPackDecompressNextBlock(u8* dst);

s32 AkaoExec(void);

void SysCdromSetLzsExtract(void* src, void* dst);

void SystemLzsDecompress(u8* src, u8* dst);

typedef enum {
    SYNC_NONE = 0x0,
    SYNC_WAITING = 0x1,
    SYNC_DONE = 0x2,
} ScriptSyncState;

typedef enum {
    SMODE_NONE = 0x0,
    SMODE_WALK = 0x1,
    SMODE_JUMP = 0x3,
    SMODE_LADDER_V = 0x4,
    SMODE_LADDER_H = 0x5, // set by LADER, but nothing moves the model in this version
} ScriptedMoveMode;

typedef enum {
    FFT_INSTANT,
    FFT_INV4_TO_FIELD_SUB,
    FFT_FIELD_TO_INV4_SUB,
    // Fade to black when changing field map.
    FFT_SYS_FADE_TO_BLACK_FIELD_CHANGE,
    FFT_INSTANT_BLACK,
    FFT_STANDARD_TO_FIELD_ADD,
    FFT_FIELD_TO_STANDARD_ADD,
    FFT_INSTANT_INV1_SUB_HOLD_FIELD,
    FFT_INSTANT_INV1_SUB_HOLD_COLOR,
    FFT_INSTANT_STANDARD_ADD_HOLD_FIELD,
    FFT_INSTANT_STANDARD_ADD_HOLD_COLOR,
    FFT_FIELD_TO_STANDARD_ADD_HOLD_COLOR,
    FFT_FIELD_TO_STANDARD_SUB_HOLD_COLOR,
    // Fade to black when opening menu.
    FFT_SYS_FADE_TO_BLACK_MENU,
} FieldFadeType;

extern volatile s16 g_PrevGameState; // enum GameState
extern FieldState g_FieldState;
extern SaveWork Savemap;
extern s16 g_PlayerModelId;

extern s16 g_FieldCurrentMap;

extern FadePrims g_FadePrims[2];

extern u8 g_FieldScriptPriority[MAX_ENTITIES];

typedef enum {
    SAVED_BACK_ROW = 0x1,
    SAVED_LIMIT_READY = 0x2,
} SavedStatusFlags;

typedef enum {
    TARGET_ENABLE_SELECTION = 0x01, // cursor moves to the field; a target can be picked
    TARGET_START_ENEMY_ROW = 0x02,  // cursor starts on the first enemy row
    TARGET_MULTIPLE_DEFAULT = 0x04, // cursor selects every target in a row
    TARGET_TOGGLE_MULTIPLE = 0x08,  // player may switch single/multi (splits damage)
    TARGET_ONE_ROW_ONLY = 0x10,     // cursor is locked to one row
    TARGET_SHORT_RANGE = 0x20,      // halved physical damage unless both are front row
    TARGET_ALL_ROWS = 0x40,         // cursor selects viable targets across every row
    TARGET_RANDOM = 0x80,           // one of the selected targets is picked at random
} TargetFlags;

typedef enum {
    MENU_OPTION_NONE = 0x00,
    MENU_OPTION_EMPTY = 0x01,
    MENU_OPTION_DISABLED = 0x02, // greyed out and can't be selected
    MENU_OPTION_ALL_TARGETS = 0x04,
    MENU_OPTION_MULTI_TARGET = 0x10, // shows the multi-target icon (red arrow >)
} BattleMenuOptionFlags;

typedef enum {
    ATTACK_NO_HEAL = 0x1, // clear if it restores instead of damaging
    ATTACK_NOT_MP = 0x2,  // clear if it affects MP instead of HP
} AttackRecordFlags;

// From the main program, for the overlays
extern volatile s16 g_VSyncFlag; // set by every VSync callback
typedef struct {
    u16 flags; // BATTLE_LOST
} BattleMode;

#define BATTLE_LOST 1

extern BattleMode g_BattleMode;

extern s16 g_BattleSceneId;
extern s32 g_BattleMessageUnit; // unit the battle message is about
extern u8* g_FontWidths;
extern volatile u16 g_Pad0Keys;
extern u16 g_Pad0KeysPressed;
extern u16 g_Pad0KeysRepeat;
extern volatile s16 g_RenderBufferIndex;
s32 SysRandomTwoBytes(void);
void SysMenuInitBattleResult(void);
void InputUpdateKeyStates(void);
void InputUpdateBattleKeyStates(void);
void DebugTextInit(void);
void DebugTextDraw(void);
void DebugHexDump(u8* data, s32 size);
u8* SysKernGetString(s32 type, s32 index);
u8* SysKernGetDescription(s32 type, s32 id);
s32 SysKernGetConditionSubmenu(s32 type, s32 id);
extern volatile s16 g_GameState; // enum GameState

// What the party gets for a battle
typedef struct {
    s32 exp;
    s32 ap;
    s32 gil;
    CharacterLevelData levels[NUM_PARTY];
    BattleItemReward items[4];
} BattleRewards;

extern s32 g_ResultsExpStart[NUM_PARTY];   // exp before the battle
extern u32 g_ResultsExpCounted[NUM_PARTY]; // part of the gained exp shown so far, 8 bits of fraction
extern s32 g_ResultsExpGained[NUM_PARTY];
extern u16 g_ResultsExpFraction[NUM_PARTY]; // its overflow adds the next step
extern s32 g_LevelUpExp[NUM_PARTY];         // total exp at which the next level is reached
extern BattleRewards g_BattleRewards;

#endif
