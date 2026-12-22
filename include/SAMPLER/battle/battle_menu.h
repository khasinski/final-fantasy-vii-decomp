#ifndef BATTLE_MENU_H
#define BATTLE_MENU_H

// The battle menu: the strip of windows at the bottom of the screen, the lists it opens,
// the target cursor and the message banner. Everything here is private to the BATTLE overlay.
#include "battle/battle_private.h"
#include "main/sysmenu.h"

#define BATTLE_SCREEN_WIDTH 320
#define BATTLE_VIEW_HEIGHT 166 // the menu strip starts on this line of each frame buffer
#define BATTLE_MENU_HEIGHT 74
#define BATTLE_MENU_Y(db) ((db) == 0 ? 240 + BATTLE_VIEW_HEIGHT : BATTLE_VIEW_HEIGHT) // strip of the buffer being shown

#define TARGET_CURSOR_WIDTH 24
#define TARGET_CURSOR_HEIGHT 16

// The widgets. One of them at a time takes the input (g_BattleMenuModalWidgetId), any number is drawn.
typedef enum {
    WIDGET_NONE = -1,
    WIDGET_STATUS = 0, // names, HP, MP, gauges; as the modal widget: picking a target
    WIDGET_COMMAND = 1,
    WIDGET_CHANGE = 2,
    WIDGET_DEFEND = 3,
    WIDGET_ENEMY_SKILL = 4,
    WIDGET_ITEM = 5,
    WIDGET_MAGIC = 6,
    WIDGET_SUMMON = 7,
    WIDGET_MANIPULATE = 19,    // attacks of the manipulated enemy
    WIDGET_TARGET_COUNT = 20,  // how a spell is cast: once, on all targets or four times
    WIDGET_TARGET_STATUS = 21, // the party's HP, MP or status while an item or a spell is aimed
    WIDGET_ACTION_NAME = 22,
    WIDGET_HELP = 23,
    WIDGET_LIMIT = 24,
    NUM_WIDGETS = 32,
} BattleMenuWidgetId;

typedef enum {
    WIDGET_STATE_CLOSED,
    WIDGET_STATE_OPENING,
    WIDGET_STATE_OPEN,
    WIDGET_STATE_CLOSING,
} BattleMenuWidgetState;

// What picking a command does: ActiveCharCommandMenu.initialCursorAction
typedef enum {
    CURSOR_ACTION_TARGET,
    CURSOR_ACTION_MAGIC,
    CURSOR_ACTION_SUMMON,
    CURSOR_ACTION_ITEM,
    CURSOR_ACTION_ENEMY_SKILL,
    CURSOR_ACTION_THROW,
    CURSOR_ACTION_LIMIT,
} BattleCursorAction;

// g_BattleTargetMode: which side the target cursor is on, and whether it takes the whole side
typedef enum {
    TARGET_MODE_ANY = 0,
    TARGET_MODE_PARTY = 1,
    TARGET_MODE_ENEMY = 2,
    TARGET_MODE_ALL = 4, // flag
    TARGET_MODE_ALL_PARTY = TARGET_MODE_ALL | TARGET_MODE_PARTY,
    TARGET_MODE_ALL_ENEMIES = TARGET_MODE_ALL | TARGET_MODE_ENEMY,
} BattleTargetMode;

// g_BattleTargetCountKind: what the spell can do besides being cast once on one target
typedef enum {
    TARGET_COUNT_ONE,
    TARGET_COUNT_ALL,
    TARGET_COUNT_QUAD,
    TARGET_COUNT_ALL_QUAD,
} BattleTargetCountKind;

// g_BattleTargetStatusKind
enum {
    TARGET_STATUS_HP,
    TARGET_STATUS_MP,
    TARGET_STATUS_CONDITION,
};

// BattlePlayMenuSound
enum {
    MENU_SOUND_CURSOR = SFX_MENU_CURSOR_MOVE,
    MENU_SOUND_OPEN = SFX_MENU_CONFIRMED,
    MENU_SOUND_BAD = SFX_MENU_BAD,
    MENU_SOUND_BACK = SFX_MENU_BACK,
};

// Messages of STRING_BATTLE_MESSAGE
enum {
    BATTLE_TEXT_ALL_ALLIES = 0x05,
    BATTLE_TEXT_ALL_ENEMIES = 0x06,
    // the choices of WIDGET_TARGET_COUNT, each followed by its help
    BATTLE_TEXT_CAST_ONCE = 0x1E,
    BATTLE_TEXT_CAST_ONCE_HELP = 0x1F,
    BATTLE_TEXT_CAST_ALL = 0x20,
    BATTLE_TEXT_CAST_ALL_HELP = 0x21,
    BATTLE_TEXT_CAST_QUAD = 0x22,
    BATTLE_TEXT_CAST_QUAD_HELP = 0x23,
    BATTLE_TEXT_CAST_ALL_QUAD = 0x24,
    BATTLE_TEXT_LIMIT_READY = 0x27, // one for each character
    BATTLE_TEXT_USES_LEFT = 0x2D,
};

// Character codes
#define CHAR_FIRST_HALF_VOICED 0x29 // kana with a voicing mark come first, then those with the round mark
#define CHAR_FIRST_UNVOICED 0x33
#define CHAR_SPACE 0x3F
#define CHAR_KANJI_1 0xFA // the next byte is a character of the second to sixth font page
#define CHAR_KANJI_2 0xFB
#define CHAR_KANJI_3 0xFC
#define CHAR_KANJI_4 0xFD
#define CHAR_KANJI_5 0xFE
#define CHAR_END 0xFF

// CLUT row (y) of the menu texture's palettes; column x of the frame buffer
#define MENU_CLUT_X 256
#define MENU_CLUT_Y 480
#define FONT_CLUT_Y 496

#define FONT_CELL 12
#define FONT_COLUMNS 21

typedef struct {
    s16 left;
    s16 top;
    s16 right;
    s16 bottom;
} BattleMenuBox;

// Geometry of a widget. While it opens, cur is the part that is drawn and offset centres it.
typedef struct {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
    s16 offsetX;
    s16 offsetY;
    s16 curW;
    s16 curH;
    s16 boxCount;
    BattleMenuBox boxes[16]; // windows of the frame
    u8* sprites;             // see BattleMenuDrawFrameSprites
} BattleMenuFrame;

// Cursor and scroll position of every list, kept for each party member
typedef struct {
    MenuTable command;
    MenuTable item;
    MenuTable magic;
    MenuTable summon;
    MenuTable enemySkill;
    MenuTable limit;
    MenuTable targetCount;
    MenuTable unused[24];
    MenuTable manipulate;
} BattleMenuTables;

// The sprites of a frame are packed: a count (s16), then for each sprite its kind, palette row, u and v
// (bytes), x and y (s16), and for FRAME_SPRITE_ANY also w and h.
typedef enum {
    FRAME_SPRITE_8,
    FRAME_SPRITE_16,
    FRAME_SPRITE_ANY,
} BattleFrameSpriteKind;

typedef union {
    u8* b;
    s16* h;
} BattleSpriteCursor;

typedef struct {
    s16 visibleRows; // rows shown at once, sets slider length
    s16 totalRows;   // rows in the whole list, the divisor
    s16 topRow;      // index of the first visible row
    RECT track;      // full extent of the scrollbar
} MenuScrollbar;

typedef struct {
    u16 x;
    u16 y;
    s16 w;
    u16 h;
    s16 barValue;  // length of the main fill, same scale as max
    s16 max;       // full-scale value
    s16 barMode;   // 0 = still, 1 = rising, 2 = falling
    s16 fillValue; // length of the bar behind it while the value changes
    u8 r, g, b;    // colour of the main fill
} MenuHpMpBar;

// Attack of a manipulated enemy
typedef struct {
    u8 attackIndex;
    u8 initialCursorAction;
    u8 targetFlags;
    u8 menuOptionFlags;
} BattleManipulateAttack;

typedef struct {
    s32 value;
    s16 x;
    s16 y;
    s16 z;
    s16 w;
} BattleEventVector;

extern BattleMenuFrame g_BattleMenuFrames[];
extern void (*g_BattleMenuWidgetInit[])(void);
extern void (*g_BattleMenuWidgetUpdate[])(void);
extern s16 g_BattleMenuPartySlot;    // whose turn the menu is for
extern s32 g_BattleManipulatedEnemy; // enemy slot the manipulate list is for
extern s32 g_BattleMenuInputLocked;  // the frame's button press has been used
extern s32 g_BattleCursorMemory;     // lists keep their cursor
extern u8 g_BattleMenuOpenSoundPlayed;
extern s16 g_BattleMenuBusy;
extern DVECTOR g_BattleHandCursorPos;
extern s16 g_BattleLimitCursorHidden;

// The action being put together
extern s16 g_BattleMenuCommandId;      // BattleCommand
extern s16 g_BattleMenuActionId;       // spell, item, ... of the command
extern s16 g_BattleMenuListIndex;      // place of the action in its list
extern u16 g_BattleMenuTargetFlags;    // TargetFlags
extern s16 g_BattleMenuLimitSlot;      // party member that uses the Limit
extern s16 g_BattleTargetReturnWidget; // widget to go back to from picking a target

// Casting a spell on all targets or four times
extern s16 g_BattleTargetCountActive;       // 1: the action takes all targets
extern u16 g_BattleTargetCountReturnWidget; // widget to go back to from this prompt
extern u8* g_BattleTargetCountSprites[2];   // frame of the prompt: two choices, all four
extern u8 g_BattleTargetCountHeights[2];

// The target cursor
extern u16 g_BattleTargetMask; // units that can be picked
#define TARGET_IN_MASK(unit) ((g_BattleTargetMask >> (unit)) & 1)
#define PARTY_UNIT_MASK 7
#define ENEMY_UNIT_MASK 0xFFF8
extern s32 g_BattleTargetMode;
extern s32 g_BattleTargetUnit;
extern s32 g_BattleTargetBlinkUnit;  // with several targets the cursor goes round them
extern s32 g_BattleTargetCursorUnit; // unit the cursor is drawn on
extern s16 g_BattleTargetInvalid;

// Drawing
extern u8 g_BattleWidgetLayer; // widgets drawn so far, each has five OT entries
extern s32 g_BattleMenuDbIndex;
extern s32 g_BattleMenuLastDbIndex; // g_dbIndex the last time
extern OT_TYPE g_BattleWidgetOt[][64];
extern OT_TYPE g_TargetCursorOt[][2];
extern DR_ENV g_BattleSceneDrEnvs[][4]; // drawing area of the scene, set but not used
extern u8 g_BattleMenuPolyBuffers[2][0x3000];

extern s16 g_MenuTexturePageX;
extern s16 g_MenuTexturePageY;
extern DR_ENV g_BattleWidgetDrEnv;
extern TILE g_BattleLimitTintTiles[2];
extern u8 g_BattleTextLength; // characters BattleDrawString and BattleDraw8widthFont draw at most

// The target cursor is drawn over the finished picture: what is under it is saved and put back.
extern SPRT g_TargetCursorSprts[];
extern SPRT g_TargetCursorSaveSprts[];
extern SPRT g_TargetCursorRestoreSprts[];
extern s16 g_TargetCursorIcon; // 0 = pointing right, 1 = pointing left, 2 = crossed out
extern s16 g_TargetCursorErase;

// Banner
extern s16 g_BattleLimitMessageActive;
extern s16 g_BattleLimitMessageUnit; // character ID
extern s16 g_BattleLimitMessageFrames;
extern s16 g_BattleHelpEnabled;
extern u8* g_BattleBannerText;
extern RECT g_BattleBannerTexWindows[3];
extern BattleSpriteCursor g_BattleBannerSpriteCursor;
extern BattleSpriteCursor g_BattleFrameSpriteCursor;

// HP and MP go to their new value step by step; values are << 8
extern s32 g_BattleShownHp[NUM_PARTY];
extern s32 g_BattleShownMp[NUM_PARTY];
extern u8 g_BattleHpBarModes[]; // MenuHpMpBar.barMode
extern u8 g_BattleMpBarModes[];
extern u8 g_BattleLimitBarColors[8][3];

// Command and limit windows
extern u8* g_BattleCommandWindowSprites[]; // by number of columns
extern u8 g_BattleCommandWindowWidths[];
extern u8* g_BattleLimitWindowSprites[]; // by number of limits
extern u8 g_BattleLimitWindowHeights[];
extern u8 g_BattleLimitTintHeights[];
extern u8 g_BattleTimesText[]; // the multiplication sign in front of a number

extern s16 g_BattleStatusBlinkTimers[3];
extern u8 g_BattleMenuFlag;
extern s32 g_BattleDebugDumpFrames;

// added to the colour every frame

// Events for the VSync interrupt
extern s32 g_BattleEventVectorCount;
extern BattleEventVector g_BattleEventVectors[];

// main

extern u16 g_Pad1BattleKeysPressed;
extern u16 g_Pad1BattleKeysRepeat;

void BattleQueuePendingAction(s16 unit, s16 command, s16 action, u16 targets, u16 allTargets, s16 listIndex);

extern u16 g_BattleAtbPaused;
extern u8 g_BattleTargetCountKind;
extern s32 g_BattleAllUsesLeft;
extern s32 g_BattleQuadUsesLeft;
extern volatile s32 g_BattleMenuFrameCount;
extern DRAWENV g_BattleWidgetDrawEnv;
extern BattleMenuTables g_BattleMenuTables[NUM_PARTY];
extern s16 g_BattleTargetStatusKind;
extern s16 g_BattleLimitCount;
extern BattleManipulateAttack g_BattleManipulateAttacks[256];

// battle_menu.c
void BattleDrawHpMpBar(OT_TYPE* ot, MenuHpMpBar* bar);
void BattleDrawScrollbar(OT_TYPE* ot, MenuScrollbar* bar);

// battle_window.c
void BattleMenuDrawCommands(OT_TYPE* ot, BattleMenuTables* tables);

#endif
