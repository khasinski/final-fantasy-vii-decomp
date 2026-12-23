//! PSYQ=3.3 CC1=2.7.2
#include "menu/menu.h"

#ifdef NAME_MENU_LATIN
#define NAME_LEN 9
#define LATIN_LINES 7
#else
#define NAME_LEN 6
#define LATIN_LINES 5
#define KEYBOARD_COLUMNS 10
#define KEYBOARD_LINES 9
#define LATIN_X 48
#endif
#define CHOCOBO_NAME_LEN 6
#define NAME_END 0xFF
#define NAME_CHOCOBO 9 // the entry after the nine characters
#define NUM_CHARACTERS 9

#define MAX_LEVEL 99
#define MAX_EXP 999999999
#define BAR_WIDTH 61

typedef enum {
    KEYBOARD_HIRAGANA,
    KEYBOARD_KATAKANA,
    KEYBOARD_LATIN,
    NUM_KEYBOARDS,
} KeyboardPage;

typedef enum {
    NAME_TABLE_KEYBOARD,
    NAME_TABLE_COMMANDS,
} NameMenuTable;

typedef enum {
#ifndef NAME_MENU_LATIN
    NAME_COMMAND_HIRAGANA,
    NAME_COMMAND_KATAKANA,
    NAME_COMMAND_LATIN,
#endif
    NAME_COMMAND_SPACE,
    NAME_COMMAND_DELETE,
    NAME_COMMAND_ENTER,
    NAME_COMMAND_DEFAULT,
    NUM_NAME_COMMANDS,
} NameCommand;

typedef enum {
    FADE_DONE = -1,
    FADE_IN,
    FADE_NONE,
    FADE_OUT,
} FadeState;

// A character being levelled up. Stats 0..5 are the primary stats, 6 is HP
// and 7 is MP, in SavePartyMember order.
typedef struct {
    s32 tier; // level bracket, 0..7, indexes the growth curve
    u8 charId;
    u8 level;
    u8 pad[2];
    u16 baseStat[8];
    u16 stat[8];
    u8* curve;
    u32 expStart;
    u32 exp;
    s32 expGain;
    s32 startLevelExp;
    s32 nextLevelExp[16];
    u32 expLevelStart;
    u32 expLevelEnd;
} LevelUpRow;

void JoinParty(SavePartyMember* member);

#ifdef NAME_MENU_LATIN
extern s32 g_NameFadeLevel;
extern u8* g_NamePortraits[10];
extern u8 g_CheatNames[6][16];
extern u8 g_DefaultNames[10][12];
extern u8 g_NameCommandLabels[NUM_NAME_COMMANDS][COMMAND_LABEL_SIZE];
extern u8 g_KeyboardHiragana[];
extern u8 g_KeyboardKatakana[];
extern u8 g_KeyboardLatin[KEYBOARD_COLUMNS * LATIN_LINES];
extern s32 g_NameMenuTable;
extern s32 g_KeyboardPage;
extern s32 g_NameCharacter;
#else
s32 g_NameFadeLevel = 255;
u8 s_CloudTim[] = {
#include "namemenu/CloudTim.inc"
};
u8 s_BarretTim[] = {
#include "namemenu/BarretTim.inc"
};
u8 s_TifaTim[] = {
#include "namemenu/TifaTim.inc"
};
u8 s_AerithTim[] = {
#include "namemenu/AerithTim.inc"
};
u8 s_RedXiiiTim[] = {
#include "namemenu/RedXiiiTim.inc"
};
u8 s_YuffieTim[] = {
#include "namemenu/YuffieTim.inc"
};
u8 s_CaitSithTim[] = {
#include "namemenu/CaitSithTim.inc"
};
u8 s_VincentTim[] = {
#include "namemenu/VincentTim.inc"
};
u8 s_CidTim[] = {
#include "namemenu/CidTim.inc"
};
u8 s_ChocoboTim[] = {
#include "namemenu/ChocoboTim.inc"
};
// TIM files
u8* g_NamePortraits[10] = {
    s_CloudTim, s_BarretTim, s_TifaTim, s_AerithTim, s_RedXiiiTim, s_YuffieTim, s_CaitSithTim, s_VincentTim, s_CidTim,
    s_ChocoboTim,
};
u8 g_CheatNames[6][16] = {
    _S("ポップアップ"),
    _S("マジますクレ"),
    _S("サモますクレ"),
    _S("コマますクレ"),
    _S("ゼロますクレ"),
    _S("なカざＷＡ\xE6"),
};
u8 g_DefaultNames[10][12] = {
    _S("クラウド"),
    _S("バレット"),
    _S("ティファ"),
    _S("エアリス"),
    _S("レッド\xE6"),
    _S("ユフィ"),
    _S("ケット・シー"),
    _S("ヴィンセント"),
    _S("シド"),
    _S("チョコボ"),
};
u8 g_NameCommandLabels[8][8] = {
    _S("ひらがな"),
    _S("カタカナ"),
    _S("えいすう"),
    _S("スペース"),
    _S("さくじょ"),
    _S("けってい"),
    _S("デフォルト"),
    _S("やりなおし"),
};
u8 g_KeyboardHiragana[92] = {
    107, 109, 105, 111, 113, 165, 167, 169, 171, 173, 75, 77, 79, 81, 83, 11, 13, 15, 17, 19, 85, 87, 89, 91, 93, 21,
    23, 25, 27, 29, 95, 97, 99, 101, 103, 31, 33, 35, 37, 39, 115, 117, 119, 121, 123, 63, 63, 63, 63, 209, 65, 67,
    69, 71, 73, 1, 3, 5, 7, 9, 125, 127, 129, 131, 133, 42, 44, 46, 48, 50, 145, 147, 149, 159, 161, 163, 157, 63,
    61, 62, 135, 137, 139, 141, 143, 151, 155, 153, 174, 175, 0, 0,
};
u8 g_KeyboardKatakana[92] = {
    106, 108, 104, 110, 112, 164, 166, 168, 170, 172, 74, 76, 78, 80, 82, 10, 12, 14, 16, 18, 84, 86, 88, 90, 92, 20,
    22, 24, 26, 28, 94, 96, 98, 100, 102, 30, 32, 34, 36, 38, 114, 116, 118, 120, 122, 215, 216, 223, 224, 208, 64,
    66, 68, 70, 72, 0, 2, 4, 6, 8, 124, 126, 128, 130, 132, 41, 43, 45, 47, 49, 144, 146, 148, 158, 160, 162, 156,
    40, 206, 210, 134, 136, 138, 140, 142, 150, 154, 152, 213, 212, 0, 0,
};
u8 g_KeyboardLatin[52] = {
    180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191, 192, 193, 194, 195, 196, 197, 198, 199, 200, 201,
    202, 203, 204, 205, 63, 178, 219, 220, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 207, 211, 63, 63, 214, 63, 63,
    217, 218, 230, 0, 0,
};
s32 g_NameMenuTable = -1; // the one the cursor is in
s32 g_KeyboardPage = 0;
s32 g_NameCommandLines[NUM_NAME_COMMANDS] = {0, 1, 2, 4, 5, 7, 8};
s32 g_NameCharacter = 0;
#endif
SavePartyMember g_InitialCharacters[12] = {
    {
        0,
        6,
        30,
        20,
        30,
        23,
        6,
        14,
        0,
        0,
        0,
        0,
        0,
        0,
        1,
        110,
        {35, 76, 79, 85, 68, 255, 255, 255, 255, 255, 255, 255},
        0,
        2,
        255,
        0,
        255,
        56,
        1,
        0,
        0,
        0,
        0,
        740,
        740,
        170,
        170,
        0,
        65535,
        65535,
        610,
        {0xFFFFFF34, 0xFFFFFF17, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        {0xFFFFFF32, 0xFFFFFF37, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        35,
    },
    {
        1,
        1,
        24,
        18,
        16,
        12,
        5,
        13,
        0,
        0,
        0,
        0,
        0,
        0,
        1,
        122,
        {34, 65, 82, 82, 69, 84, 255, 255, 255, 255, 255, 255},
        32,
        2,
        255,
        0,
        255,
        0,
        1,
        0,
        0,
        0,
        0,
        600,
        600,
        150,
        150,
        0,
        65535,
        65535,
        10,
        {0xFFFFFF4E, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        {0xFFFFFF4C, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        0,
    },
    {
        2,
        1,
        17,
        15,
        15,
        14,
        7,
        14,
        0,
        0,
        0,
        0,
        0,
        0,
        1,
        25,
        {52, 73, 70, 65, 255, 255, 255, 255, 255, 255, 255, 255},
        16,
        3,
        255,
        0,
        255,
        0,
        1,
        0,
        0,
        0,
        0,
        500,
        500,
        200,
        200,
        0,
        65535,
        65535,
        8,
        {0xFFFFFF55, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        {0xFFFFFF35, 0xFFFFFF17, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        0,
    },
    {
        3,
        1,
        10,
        11,
        13,
        14,
        5,
        14,
        0,
        0,
        0,
        0,
        0,
        0,
        1,
        20,
        {33, 69, 82, 73, 84, 72, 255, 255, 255, 255, 255, 255},
        62,
        0,
        255,
        0,
        254,
        0,
        1,
        0,
        0,
        0,
        0,
        177,
        177,
        23,
        23,
        0,
        65535,
        65535,
        0,
        {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        0,
    },
    {
        4,
        1,
        10,
        12,
        11,
        10,
        10,
        14,
        0,
        0,
        0,
        0,
        0,
        0,
        1,
        106,
        {50, 69, 68, 230, 255, 255, 255, 255, 255, 255, 255, 255},
        48,
        3,
        255,
        0,
        255,
        0,
        1,
        0,
        0,
        0,
        0,
        221,
        221,
        17,
        17,
        0,
        65535,
        65535,
        12,
        {0x3E831, 0x3E817, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        {37, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        0,
    },
    {
        5,
        1,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        1,
        43,
        {57, 85, 70, 70, 73, 69, 255, 255, 255, 255, 255, 255},
        87,
        4,
        255,
        0,
        255,
        0,
        1,
        0,
        0,
        0,
        0,
        100,
        100,
        5,
        5,
        0,
        65535,
        65535,
        0,
        {0x12C27, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        0,
    },
    {
        6,
        1,
        10,
        11,
        13,
        11,
        5,
        15,
        0,
        0,
        0,
        0,
        0,
        0,
        1,
        0,
        {35, 65, 73, 84, 0, 51, 69, 73, 84, 72, 255, 255},
        101,
        5,
        255,
        0,
        255,
        0,
        1,
        0,
        0,
        0,
        0,
        224,
        224,
        18,
        18,
        0,
        65535,
        65535,
        14,
        {42, 0x1B583A, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        0,
    },
    {
        7,
        1,
        9,
        10,
        11,
        11,
        5,
        14,
        0,
        0,
        0,
        0,
        0,
        0,
        1,
        55,
        {54, 73, 78, 67, 69, 78, 84, 255, 255, 255, 255, 255},
        114,
        5,
        255,
        0,
        255,
        0,
        1,
        0,
        0,
        0,
        0,
        178,
        178,
        18,
        18,
        0,
        65535,
        65535,
        16,
        {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        0,
    },
    {
        8,
        1,
        12,
        12,
        11,
        10,
        6,
        14,
        0,
        0,
        0,
        0,
        0,
        0,
        1,
        63,
        {35, 73, 68, 255, 255, 255, 255, 255, 255, 255, 255, 255},
        73,
        6,
        255,
        0,
        255,
        0,
        1,
        0,
        0,
        0,
        0,
        223,
        223,
        15,
        15,
        0,
        65535,
        65535,
        18,
        {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        0,
    },
    {
        9,
        1,
        12,
        12,
        11,
        10,
        6,
        5,
        0,
        0,
        0,
        0,
        0,
        0,
        1,
        0,
        {255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255},
        0,
        1,
        0,
        0,
        254,
        7,
        1,
        0,
        0,
        0,
        0,
        140,
        140,
        4,
        4,
        0,
        65535,
        65535,
        12,
        {10, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        116,
    },
    {
        10,
        50,
        85,
        72,
        68,
        70,
        52,
        46,
        0,
        0,
        0,
        0,
        0,
        0,
        1,
        0,
        {51, 69, 80, 72, 73, 82, 79, 84, 72, 255, 255, 255},
        127,
        6,
        8,
        0,
        255,
        0,
        1,
        0,
        0,
        0,
        0,
        3840,
        3840,
        460,
        460,
        0,
        65535,
        65535,
        0x4E3B6,
        {0xFFFFFF37, 0xFFFFFF35, 0xFFFFFF33, 0xFFFFFF17, 0xFFFFFF31, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        {0xFFFFFF32, 0xFFFFFF17, 0xFFFFFF34, 0xFFFFFF17, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        59562,
    },
    {
        255,
        255,
        255,
        255,
        255,
        255,
        255,
        255,
        255,
        255,
        255,
        255,
        255,
        255,
        255,
        255,
        {255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255},
        255,
        255,
        255,
        255,
        255,
        255,
        65535,
        65535,
        65535,
        65535,
        65535,
        65535,
        65535,
        65535,
        65535,
        0xFFFFFFFF,
        65535,
        65535,
        0xFFFFFFFF,
        {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF},
        0xFFFFFFFF,
    },
};
u8 g_NameEmptyText[4] = {255, 0, 0, 0};
s32 g_CheatMagicMateria[21] = {
    49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 64, 65, 68, 69, 70, 71, 72,
};
s32 g_CheatSummonMateria[16] = {
    74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89,
};
s32 g_CheatCommandMateria[7] = {36, 37, 39, 40, 41, 42, 43};
s32 g_CheatBahamutMateria[2] = {81, 85};
OT_TYPE* g_NameOT;
OT_TYPE g_NameOTs[2];
MenuTable g_NameMenuTables[3];
u8 g_NameBuffer[16];
u8 g_NameLength;
DRAWENV g_NameDrawEnvs[2];
DISPENV g_NameDispEnvs[2];
u8 g_NameFontBackup[10240];
s32 g_NameBufferIndex;
s32 g_NameFadeState;

static void PlaySfx(u16 id) {
    g_AkaoCmd.opcode = AKAO_PLAY_MENU_SOUND;
    g_AkaoCmd.params[0] = id;
    g_AkaoCmd.params[1] = id;
    AkaoExec();
}

// Covers the screen with the fade tile and steps its level; returns the new level.
static s32 NameMenuDoFade(s32 step) {
    RECT rect;

    setTile(g_PolyPtr.tile);
    SetSemiTrans(g_PolyPtr.tile, 1);
    g_PolyPtr.tile->x0 = 0;
    g_PolyPtr.tile->y0 = 0;
    g_PolyPtr.tile->w = 384;
    g_PolyPtr.tile->h = 232;
    g_PolyPtr.tile->r0 = g_NameFadeLevel;
    g_PolyPtr.tile->g0 = g_NameFadeLevel;
    g_PolyPtr.tile->b0 = g_NameFadeLevel;
    AddPrim(g_CurrentOT, g_PolyPtr.tile++);
    setRECT(&rect, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, 0x5F, &rect);
    g_NameFadeLevel += step;
    if (g_NameFadeLevel < 0) {
        g_NameFadeLevel = 0;
    }
    if (g_NameFadeLevel > 255) {
        g_NameFadeLevel = 255;
    }
    return g_NameFadeLevel;
}

// Test data: 99 of every item, every materia and all characters in the PHS.
static void FillInventory(void) {
    s32 i;
    s32 id;

    for (i = 0; i < 320; i++) {
        Savemap.inventory[i] = i | (99 << 9);
    }
    for (i = 0; i < 256; i++) {
        id = i - i / 91 * 91;
        // Materia ids nothing is assigned to.
        Savemap.materia[i] =
            (id == 46 || id == 47 || id == 45 || id == 38 || id == 63 || id == 66 || id == 67 || id == 17) ? 29 : id;
    }
    Savemap.materia[0] = 53;
    Savemap.phs_visibility_mask = 0xFFFF;
}

static void RestoreCharacter(s32 id) { Savemap.party[id] = g_InitialCharacters[id]; }

static void SetDefaultName(void) {
    s32 i;

    i = 0;
    g_NameLength = 0;
    for (; i < 15; i++) {
        g_NameBuffer[i] = g_DefaultNames[g_NameCharacter][i];
        if (g_DefaultNames[g_NameCharacter][i] == NAME_END) {
            g_NameBuffer[i + 1] = NAME_END;
            if (i >= NAME_LEN) {
                g_NameLength = NAME_LEN - 1;
            }
            return;
        }
        g_NameLength++;
    }
}

// SysMenuSetCursorMovement for a table that does not scroll.
#define SET_TABLE(table, columns, rows, wrapX, wrapY)                                                                  \
    (table).column = 0;                                                                                                \
    (table).row = 0;                                                                                                   \
    (table).numColumns = columns;                                                                                      \
    (table).numRowsPerPage = rows;                                                                                     \
    (table).colOffset = 0;                                                                                             \
    (table).rowOffset = 0;                                                                                             \
    (table).numTotalColumns = columns;                                                                                 \
    (table).numTotalRows = rows;                                                                                       \
    (table).wrapModeX = wrapX;                                                                                         \
    (table).wrapModeY = wrapY;                                                                                         \
    (table).scrollAnimX = 0;                                                                                           \
    (table).scrollAnimY = 0;                                                                                           \
    (table).scrolling = 0

static void NameMenuInit(void) {
    g_NameMenuTable = NAME_TABLE_KEYBOARD;
#ifdef NAME_MENU_LATIN
    g_KeyboardPage = KEYBOARD_LATIN;
#else
    g_KeyboardPage = KEYBOARD_HIRAGANA;
#endif
    SET_TABLE(g_NameMenuTables[NAME_TABLE_KEYBOARD], KEYBOARD_COLUMNS, KEYBOARD_LINES, 0, 0);
    SET_TABLE(g_NameMenuTables[NAME_TABLE_COMMANDS], 1, NUM_NAME_COMMANDS, 0, 1);
    // Young Cloud and Sephiroth have been using these two records.
    if (g_NameCharacter == CHAR_CAITSITH) {
        RestoreCharacter(CHAR_CAITSITH);
    }
    if (g_NameCharacter == CHAR_VINCENT) {
        RestoreCharacter(CHAR_VINCENT);
    }
    if (g_NameCharacter >= 100) {
        g_NameCharacter = NAME_CHOCOBO;
    }
    SysMenuStoreFontVram(g_NameFontBackup);
    MENU_LoadTim(g_NamePortraits[g_NameCharacter], 832, 256, 384, 0);
    SetDefaultName();
}

static s32 GetKeyboardLetter(s32 page, s32 column, s32 line) {
    s32 letter;

    switch (page) {
    case KEYBOARD_HIRAGANA:
        letter = g_KeyboardHiragana[line * KEYBOARD_COLUMNS + column];
        break;
    case KEYBOARD_KATAKANA:
        letter = g_KeyboardKatakana[line * KEYBOARD_COLUMNS + column];
        break;
    case KEYBOARD_LATIN:
        letter = g_KeyboardLatin[line * KEYBOARD_COLUMNS + column];
        break;
    }
    return letter;
}

// Character names have three more slots than chocobo names.
static inline void AppendNameLetter(s32 letter, s32 limit) {
    u8 length = g_NameLength;

    if (length != limit - 1) {
        g_NameLength = length + 1;
        g_NameBuffer[length] = letter;
        g_NameBuffer[g_NameLength] = NAME_END;
    } else {
        g_NameBuffer[limit - 1] = letter;
        g_NameBuffer[limit] = NAME_END;
    }
}

static void AppendLetter(s32 letter) {
    if (NAME_LEN == CHOCOBO_NAME_LEN || g_NameCharacter != NAME_CHOCOBO) {
        AppendNameLetter(letter, NAME_LEN);
    } else {
        AppendNameLetter(letter, CHOCOBO_NAME_LEN);
    }
}

static inline void RemoveNameLetter(u8 length, s32 limit) {
    if (length != limit - 1 || g_NameBuffer[length] == NAME_END) {
        g_NameLength = length - 1;
        g_NameBuffer[g_NameLength] = NAME_END;
    } else {
        g_NameBuffer[limit - 1] = NAME_END;
    }
}

static void EraseLetter(void) {
    u8 length = g_NameLength;

    if (length != 0) {
        if (NAME_LEN == CHOCOBO_NAME_LEN || g_NameCharacter != NAME_CHOCOBO) {
            RemoveNameLetter(length, NAME_LEN);
        } else {
            RemoveNameLetter(length, CHOCOBO_NAME_LEN);
        }
    }
}

// Gives items or materia when the character has been given a cheat name.
s32 CheckCheatName(s32 cheat) {
    s32 i;
    s32 j;

    for (i = 0; i < NAME_LEN; i++) {
        if (g_CheatNames[cheat][i] != Savemap.party[g_NameCharacter].name[i]) {
            return;
        }
        if (i == NAME_LEN - 1) {
            switch (cheat) {
            case 0:
                FillInventory();
                break;
            case 1:
                for (j = 0; j < LEN(g_CheatMagicMateria); j++) {
                    SysMenuAddMateria(g_CheatMagicMateria[j] - 0x100);
                }
                break;
            case 2:
                for (j = 0; j < LEN(g_CheatSummonMateria); j++) {
                    SysMenuAddMateria(g_CheatSummonMateria[j] - 0x100);
                }
                break;
            case 3:
                for (j = 0; j < LEN(g_CheatCommandMateria); j++) {
                    SysMenuAddMateria(g_CheatCommandMateria[j] - 0x100);
                }
                break;
            case 4:
                for (j = 0; j < LEN(g_CheatBahamutMateria); j++) {
                    SysMenuAddMateria(g_CheatBahamutMateria[j] - 0x100);
                }
                break;
            }
        }
    }
}

static inline void DrawNameSlot(s32 x, s32 end, s32 i, s32 flash) {
    if (i == g_NameLength) {
        SysMenuDrawHorizontalLine(x, end, 66, flash ? 0xFFFF00 : 0x808000);
    } else {
        SysMenuDrawHorizontalLine(x, end, 66, 0xFFFFFF);
    }
}

static void NameMenuUpdate(s32 frame) {
    MenuRect win;
    RECT rect;
    s32 i;
    s32 j;
    s32 n;
    s32 x;
#ifdef NAME_MENU_LATIN
    s32 flash;
#else
    s32 color;
#endif

    if (g_NameFadeState == FADE_IN) {
        if (NameMenuDoFade(-10) == 0) {
            g_NameFadeState = FADE_NONE;
        }
    } else if (g_NameFadeState == FADE_OUT) {
        if (NameMenuDoFade(10) == 255) {
            g_NameFadeState = FADE_DONE;
        }
    }
    if (g_NameFadeState == FADE_NONE) {
        i = g_NameMenuTables[g_NameMenuTable].column;
        SysMenuHandleButtons(&g_NameMenuTables[g_NameMenuTable]);
        if (g_Pad0KeysRepeat & PAD_L1) {
            PlaySfx(SFX_MENU_CURSOR_MOVE);
#ifndef NAME_MENU_LATIN
            g_KeyboardPage--;
            if (g_KeyboardPage < 0) {
                g_KeyboardPage = NUM_KEYBOARDS - 1;
            }
#endif
        } else if (g_Pad0KeysRepeat & PAD_R1) {
            PlaySfx(SFX_MENU_CURSOR_MOVE);
#ifndef NAME_MENU_LATIN
            g_KeyboardPage = (g_KeyboardPage + 1) % NUM_KEYBOARDS;
#endif
        }
        if (g_KeyboardPage == KEYBOARD_LATIN && g_NameMenuTables[NAME_TABLE_KEYBOARD].row >= LATIN_LINES) {
            g_NameMenuTables[NAME_TABLE_KEYBOARD].row = LATIN_LINES - 1;
        }
        switch (g_NameMenuTable) {
        case NAME_TABLE_KEYBOARD:
#ifdef NAME_MENU_LATIN
            SysMenuDrawCursor(g_NameMenuTables[NAME_TABLE_KEYBOARD].column * 20 + LATIN_X - 28,
                              g_NameMenuTables[NAME_TABLE_KEYBOARD].row * 16 + 100);
#else
            SysMenuDrawCursor(g_NameMenuTables[NAME_TABLE_KEYBOARD].column * 20 + 20,
                              g_NameMenuTables[NAME_TABLE_KEYBOARD].row * 14 + 100);
#endif
            // Leaving the last column to the right goes to the commands.
            if ((g_Pad0KeysRepeat & PAD_RIGHT) && i == g_NameMenuTables[g_NameMenuTable].column &&
                !(g_Pad0Keys & (PAD_UP | PAD_DOWN))) {
                PlaySfx(SFX_MENU_CURSOR_MOVE);
                g_NameMenuTable = NAME_TABLE_COMMANDS;
            } else if (g_Pad0KeysRepeat & PAD_CIRCLE) {
                PlaySfx(SFX_MENU_CURSOR_MOVE);
                AppendLetter(GetKeyboardLetter(g_KeyboardPage, g_NameMenuTables[NAME_TABLE_KEYBOARD].column,
                                               g_NameMenuTables[NAME_TABLE_KEYBOARD].row));
            } else if (g_Pad0KeysRepeat & PAD_CROSS) {
                PlaySfx(SFX_MENU_BACK);
                EraseLetter();
            }
            break;
        case NAME_TABLE_COMMANDS:
#ifdef NAME_MENU_LATIN
            SysMenuDrawCursor(COMMAND_X - 28, g_NameMenuTables[NAME_TABLE_COMMANDS].row * 16 + 155);
#else
            SysMenuDrawCursor(276, g_NameCommandLines[g_NameMenuTables[NAME_TABLE_COMMANDS].row] * 14 + 99);
#endif
            if ((g_Pad0KeysRepeat & PAD_LEFT) && i == g_NameMenuTables[g_NameMenuTable].column) {
                PlaySfx(SFX_MENU_CURSOR_MOVE);
                g_NameMenuTable = NAME_TABLE_KEYBOARD;
            }
            if (g_Pad0KeysRepeat & PAD_CIRCLE) {
                PlaySfx(SFX_MENU_CURSOR_MOVE);
                switch (g_NameMenuTables[g_NameMenuTable].row) {
#ifndef NAME_MENU_LATIN
                case NAME_COMMAND_HIRAGANA:
                    g_KeyboardPage = KEYBOARD_HIRAGANA;
                    break;
                case NAME_COMMAND_KATAKANA:
                    g_KeyboardPage = KEYBOARD_KATAKANA;
                    break;
                case NAME_COMMAND_LATIN:
                    g_KeyboardPage = KEYBOARD_LATIN;
                    break;
#endif
#ifdef NAME_MENU_LATIN
                case NAME_COMMAND_SPACE:
                    AppendLetter(0);
                    break;
#else
                case NAME_COMMAND_SPACE:
                    // One of the blank keys.
                    AppendLetter(GetKeyboardLetter(KEYBOARD_HIRAGANA, 8, 4));
                    break;
#endif
                case NAME_COMMAND_DELETE:
                    EraseLetter();
                    break;
                case NAME_COMMAND_ENTER:
                    if (g_NameLength != 0) {
                        i = 0;
                        if (g_NameCharacter != NAME_CHOCOBO) {
                            for (; i < NAME_LEN; i++) {
                                Savemap.party[g_NameCharacter].name[i] = g_NameBuffer[i];
                                // Young Cloud, in Cait Sith's record until he joins.
                                if (g_NameCharacter == CHAR_CLOUD) {
                                    Savemap.party[CHAR_CAITSITH].name[i] = g_NameBuffer[i];
                                }
                            }
                            Savemap.party[g_NameCharacter].name[i] = NAME_END;
                        } else {
                            for (; i < CHOCOBO_NAME_LEN; i++) {
                                Savemap.memory_bank_3[i] = g_NameBuffer[i];
                            }
                            Savemap.memory_bank_3[i] = NAME_END;
                        }
                        g_NameFadeState = FADE_OUT;
                    }
                    break;
                case NAME_COMMAND_DEFAULT:
                    SetDefaultName();
                    break;
                }
            }
            break;
        }
        if (g_Pad0KeysRepeat & PAD_START) {
            g_NameMenuTable = NAME_TABLE_COMMANDS;
            g_NameMenuTables[NAME_TABLE_COMMANDS].row = NAME_COMMAND_ENTER;
            PlaySfx(SFX_MENU_CURSOR_MOVE);
        }
    }
    for (j = 0; j < KEYBOARD_LINES; j++) {
        for (i = 0; i < KEYBOARD_COLUMNS; i++) {
            switch (g_KeyboardPage) {
            case KEYBOARD_HIRAGANA:
                SysMenuDrawSingleFontLetter(i * 20 + 48, j * 14 + 98, g_KeyboardHiragana[j * 10 + i], 7);
                break;
            case KEYBOARD_KATAKANA:
                SysMenuDrawSingleFontLetter(i * 20 + 48, j * 14 + 98, g_KeyboardKatakana[j * 10 + i], 7);
                break;
            case KEYBOARD_LATIN:
#ifdef NAME_MENU_LATIN
                if (j < LATIN_LINES) {
                    SysMenuDrawSingleLetter(i * 20 + LATIN_X, j * 16 + 98, 7, g_KeyboardLatin[j * KEYBOARD_COLUMNS + i]);
                    setRECT(&rect, 0, 0, 256, 256);
                    SysMenuSetDrawMode(0, 1, 0x7E, &rect);
                }
#else
                if (j < LATIN_LINES) {
                    SysMenuDrawSingleFontLetter(i * 20 + 48, j * 14 + 98, g_KeyboardLatin[j * KEYBOARD_COLUMNS + i], 7);
                }
#endif
                break;
            }
        }
    }
#ifdef NAME_MENU_LATIN
    setRECT(&rect, 0, 0, 256, 256);
    SysMenuSetDrawMode(0, 1, 0x7F, &rect);
    for (j = 0; j < NUM_NAME_COMMANDS; j++) {
        SysMenuDrawString(COMMAND_X, j * 16 + 154, g_NameCommandLabels[j], 7);
    }
    if (g_NameCharacter != NAME_CHOCOBO) {
        i = 0;
        flash = frame & 4;
        n = 111;
        x = 100;
        for (; i < NAME_LEN; i++, x += 13) {
            DrawNameSlot(x, n, i, flash);
            n += 13;
        }
    } else {
        i = 0;
        flash = frame & 4;
        n = 111;
        x = 100;
        for (; i < CHOCOBO_NAME_LEN; i++, x += 13) {
            DrawNameSlot(x, n, i, flash);
            n += 13;
        }
    }
#else
    // The lines after the page names and after the editing commands are blank.
    for (j = 0, n = 0; j < KEYBOARD_LINES; j++) {
        if (j != 3 && j != 6) {
            if (j >= 3U || g_KeyboardPage != j) {
                color = 7;
            } else {
                color = 6;
            }
            SysMenuDraw8widthFont(304, j * 14 + 98, g_NameCommandLabels[n], color);
            n++;
        }
    }
    setRECT(&rect, 0, 0, 256, 256);
    SysMenuSetDrawMode(0, 1, 0x7F, &rect);
    i = 0;
    j = frame & 4;
    n = 111;
    x = 100;
    for (; i < NAME_LEN; i++, x += 13) {
        if (i == g_NameLength) {
            SysMenuDrawHorizontalLine(x, n, 66, j ? 0xFFFF00 : 0x808000);
        } else {
            SysMenuDrawHorizontalLine(x, n, 66, 0xFFFFFF);
        }
        n += 13;
    }
#endif
    i = 0;
    n = NAME_END;
    x = 100;
    for (; i < NAME_LEN; i++, x += 13) {
        if (g_NameBuffer[i] == n) {
            break;
        }
        SysMenuDrawSingleLetter(x, 52, 7, g_NameBuffer[i]);
    }
    SysMenuDrawString(32, 14, SysKernGetString(8, 10, 8), 7);
    SysMenuDrawAvatar2(22, 36, 48, 48, 0, 0, 48, 48, 0, 0);
    setRECT(&rect, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, 0x7F, &rect);
    SysMenuSetWindowRect(&win, 0, 5, 364, 27);
    SysMenuDrawWindow(&win);
    SysMenuSetWindowRect(&win, 0, 32, 364, 56);
    SysMenuDrawWindow(&win);
    SysMenuSetWindowRect(&win, 0, 88, 284, 136);
    SysMenuDrawWindow(&win);
    SysMenuSetWindowRect(&win, 280, 88, 84, 136);
    SysMenuDrawWindow(&win);
}

// A character that has just been named joins at the party's level, healed.
static void NameMenuExit(void) {
    if (g_NameCharacter != NAME_CHOCOBO && g_NameCharacter != CHAR_CLOUD) {
        JoinParty(&Savemap.party[g_BattleCharIdToCharId[g_NameCharacter]]);
        Savemap.party[g_NameCharacter].curHP = Savemap.party[g_NameCharacter].hp_base;
        Savemap.party[g_NameCharacter].curMP = Savemap.party[g_NameCharacter].mp_base;
    }
    SysMenuRestoreFontVram(g_NameFontBackup);
}

void NAMEMENU_Main(s32 character) {
    s32 frame;

    SysMenuCreateDrawenvDispenv(g_NameDrawEnvs, g_NameDispEnvs);
    g_NameCharacter = character;
    g_NameFadeState = FADE_IN;
    frame = 0;
    NameMenuInit();
    g_NameBufferIndex = 0;
    while (1) {
        InputUpdateKeyStates();
        SysMenuSetPoly(g_MenuPolyBuffers[g_NameBufferIndex]);
        g_NameOT = &g_NameOTs[g_NameBufferIndex];
        ClearOTag(g_NameOT, 1);
        SysMenuSetOtag(g_NameOT);
        NameMenuUpdate(frame);
        if (g_NameFadeState == FADE_DONE) {
            break;
        }
        DrawSync(0);
        VSync(0);
        PutDispEnv(&g_NameDispEnvs[g_NameBufferIndex]);
        PutDrawEnv(&g_NameDrawEnvs[g_NameBufferIndex]);
        DrawOTag(g_NameOT);
        frame++;
        g_NameBufferIndex ^= 1;
    }
    VSync(0);
    NameMenuExit();
    PutDispEnv(&g_NameDispEnvs[0]);
    PutDrawEnv(&g_NameDrawEnvs[0]);
    VSync(0);
    PutDispEnv(&g_NameDispEnvs[1]);
    PutDrawEnv(&g_NameDrawEnvs[1]);
}

static void LoadLevelUpRow(LevelUpRow* p, SavePartyMember* c);
static void StoreLevelUpRow(LevelUpRow* p, SavePartyMember* c);
static void InitLevelUpRow(LevelUpRow* p);
static void GiveExp(LevelUpRow* p);
static s32 CalcTotalExp(LevelUpRow* p, s32 level);
static s32 RollGrowthRank(s32 diff);
static s32 CalcStatGrowth(LevelUpRow* p, s32 level, s32 stat);
static s32 CalcHpGrowth(LevelUpRow* p, s32 level);
static s32 CalcMpGrowth(LevelUpRow* p, s32 level);
static void GrowStat(LevelUpRow* p, s32 stat);
static void GrowMaxHp(LevelUpRow* p);
static void GrowMaxMp(LevelUpRow* p);

// Brings a new member to the average level of the others, shifted by half of the
// character's own bias. An odd bias starts from level 1 up to the level the field
// script has set.
void JoinParty(SavePartyMember* member) {
    LevelUpRow row;
    s32 level = 0;
    s32 n = 0;
    s32 bias = 0;
    s32 i;
    s32 j;

    if (member->char_id < NUM_CHARACTERS) {
        bias = (u8)g_CharacterTable[member->char_id].startLevelBias;
    }
    for (i = 0; i < NUM_CHARACTERS; i++) {
        if ((Savemap.phs_visibility_mask >> i) & 1) {
            for (j = 0; j < NUM_CHARACTERS; j++) {
                if (Savemap.party[j].char_id == i) {
                    if (i != member->char_id) {
                        n++;
                        level += Savemap.party[j].level;
                    }
                    break;
                }
            }
        }
    }
    if (n == 0) {
        n = 1;
        level = member->level;
    }
    level /= n;
    if (bias & 1) {
        level = Savemap.memory_bank_1[2];
    } else {
        level += (s8)bias / 2;
    }
    if (level <= 0) {
        level = 1;
    }
    LoadLevelUpRow(&row, member);
    if (bias & 1) {
        row.expStart = 0;
        row.level = 1;
        for (i = 0; i < 8; i++) {
            row.baseStat[i] = 0;
        }
    }
    InitLevelUpRow(&row);
    row.expGain = CalcTotalExp(&row, level - 1);
    GiveExp(&row);
    StoreLevelUpRow(&row, member);
}

static void LoadLevelUpRow(LevelUpRow* p, SavePartyMember* c) {
    p->charId = c->char_id;
    p->level = c->level;
    p->baseStat[0] = c->strength;
    p->baseStat[1] = c->vitality;
    p->baseStat[2] = c->magic;
    p->baseStat[3] = c->spirit;
    p->baseStat[4] = c->dexterity;
    p->baseStat[5] = c->luck;
    p->baseStat[6] = c->hp_base;
    p->baseStat[7] = c->mp_base;
    p->expStart = c->exp;
}

static void StoreLevelUpRow(LevelUpRow* p, SavePartyMember* c) {
    c->level = p->level;
    c->strength = p->stat[0];
    c->vitality = p->stat[1];
    c->magic = p->stat[2];
    c->spirit = p->stat[3];
    c->dexterity = p->stat[4];
    c->luck = p->stat[5];
    c->hp_base = p->stat[6];
    c->mp_base = p->stat[7];
    c->exp = p->exp;
    c->exp_to_next_level = p->expLevelEnd - p->exp;
    c->level_progress_bar = 0;
    if (p->expLevelEnd != p->expLevelStart) {
        c->level_progress_bar = (p->exp - p->expLevelStart) * BAR_WIDTH / (p->expLevelEnd - p->expLevelStart);
    }
    if (p->level >= MAX_LEVEL) {
        c->exp_to_next_level = 0;
        c->level_progress_bar = BAR_WIDTH;
    }
}

static void InitLevelUpRow(LevelUpRow* p) {
    s32 i;

    p->curve = g_CharacterTable[p->charId].curve;
    for (i = 0; i < 8; i++) {
        if (p->baseStat[i] == 0) {
            p->baseStat[i] = 1;
        }
        p->stat[i] = p->baseStat[i];
    }
    for (i = 0; i < LEN(p->nextLevelExp); i++) {
        p->nextLevelExp[i] = 0;
    }
}

// Adds expGain and levels the character up as far as it goes.
static void GiveExp(LevelUpRow* p) {
    s32 n = 0;
    s32 i;
    u32 next;

    p->exp = p->expStart + p->expGain;
    if (p->exp > MAX_EXP) {
        p->exp = MAX_EXP;
    }
    p->startLevelExp = CalcTotalExp(p, p->level - 1);
    p->expLevelStart = p->startLevelExp;
    while ((s16)p->level < MAX_LEVEL) {
        next = CalcTotalExp(p, p->level);
        p->expLevelEnd = next;
        if (n < LEN(p->nextLevelExp)) {
            p->nextLevelExp[n] = next;
            n++;
        }
        if (p->exp < next) {
            break;
        }
        for (i = 0; i < 6; i++) {
            GrowStat(p, i);
        }
        GrowMaxHp(p);
        GrowMaxMp(p);
        p->level++;
        p->expLevelStart = next;
    }
}

// Experience needed to rise from level 1 past `level`. Also picks the level bracket.
static s32 CalcTotalExp(LevelUpRow* p, s32 level) {
    s32 sum = 0;
    s32 i;
    s32 mul;

    p->tier = 0;
    if (level != 0) {
        if (level <= 60) {
            p->tier = (level - 1) / 10;
        } else {
            p->tier = (level - 61) / 20 + 6;
        }
    }
    for (i = 1; i <= level; i++) {
        mul = g_StatGrowthCurves[p->curve[8]][p->tier].mul;
        sum += mul * i * i / 10;
    }
    return sum;
}

static s32 RollGrowthRank(s32 diff) {
    diff += SysGetRandomByteFromTable() & 7;
    diff++;
    if (diff < 0) {
        diff = 0;
    } else if (diff >= 12U) {
        diff = 11;
    }
    return diff;
}

static s32 CalcStatGrowth(LevelUpRow* p, s32 level, s32 stat) {
    return g_StatGrowthCurves[p->curve[stat]][p->tier].mul * level / 100 +
           g_StatGrowthCurves[p->curve[stat]][p->tier].add;
}

static s32 CalcHpGrowth(LevelUpRow* p, s32 level) {
    return g_StatGrowthCurves[p->curve[6]][p->tier].mul * level + g_StatGrowthCurves[p->curve[6]][p->tier].add * 40;
}

static s32 CalcMpGrowth(LevelUpRow* p, s32 level) {
    return g_StatGrowthCurves[p->curve[7]][p->tier].mul * level / 10 + g_StatGrowthCurves[p->curve[7]][p->tier].add * 2;
}

static void GrowStat(LevelUpRow* p, s32 stat) {
    s32 value;

    value = p->stat[stat] + g_StatGrowthRolls[0][RollGrowthRank(CalcStatGrowth(p, p->level + 1, stat) - p->stat[stat])];
    if (value > 100) {
        value = 100;
    }
    p->stat[stat] = value;
}

static void GrowMaxHp(LevelUpRow* p) {
    s32 cur;
    s32 next;
    s32 value;

    cur = CalcHpGrowth(p, p->level);
    next = CalcHpGrowth(p, p->level + 1);
    value = p->stat[6] + (next - cur) * g_StatGrowthRolls[1][RollGrowthRank(cur * 100 / p->stat[6] - 100)] / 100;
    if (value > 9999) {
        value = 9999;
    }
    p->stat[6] = value;
}

static void GrowMaxMp(LevelUpRow* p) {
    s32 cur;
    s32 next;
    s32 value;

    cur = CalcMpGrowth(p, p->level);
    next = CalcMpGrowth(p, p->level + 1);
    value = p->stat[7] + (next - cur) * g_StatGrowthRolls[2][RollGrowthRank(cur * 100 / p->stat[7] - 100)] / 100;
    if (value > 999) {
        value = 999;
    }
    p->stat[7] = value;
}
