//! PSYQ=3.3 CC1=2.7.2
#include "menu/menu.h"

#define NUM_RESERVE_COLUMNS 3
#define NUM_RESERVE_ROWS 3

typedef enum {
    FORM_LIST_PARTY,   // the three party members
    FORM_LIST_RESERVE, // the characters waiting outside of the party
    FORM_LIST_STATUS,  // equipment and experience of the chosen character
} FormList;

// Rows of g_FormText.
typedef enum {
    FORM_TEXT_TITLE = 0,
    FORM_TEXT_SPLIT_TWO = 1,
    FORM_TEXT_SPLIT_THREE = 2,
    FORM_TEXT_MAKE_TWO = 3,
    FORM_TEXT_MAKE_THREE = 4,
    FORM_TEXT_PRESS_START = 5,
} FormText;

// Rows of g_FormStatLabels.
#define FORM_LABEL_EQUIP 23 // weapon, armor, accessory

s32 g_FormFadeLevel = 255;
#ifdef FORM_TEXT_SIZE
#include "../../../retail/formmenu/labels.inc"
#else
#define FORM_TITLE_X 294
u8 g_FormText[6][20] = {
    _S("へんせい"),
    _S("なかまを２つのパーティにわけます。"),
    _S("なかまを３つのパーティにわけます。"),
    _S("ふたりパーティーをつくってください。"),
    _S("３にんパーティーをつくってください。"),
    _S("ＳＴＡＲＴボタンでけっていです。"),
};
u8 g_FormStatLabels[35][15] = {
    _S("ぞくせい"),
    _S("ステータス"),
    _S("こうげき"),
    _S("ぼうぎょ"),
    _S("はんげん"),
    _S("むこう"),
    _S("きゅうしゅう"),
    _S(""),
    _S(""),
    _S(""),
    _S("ちから"),
    _S("すばやさ"),
    _S("たいりょく"),
    _S("まりょく"),
    _S("せいしん"),
    _S("うん"),
    _S("こうげきりょく"),
    _S("めいちゅうりつ"),
    _S("ぼうぎょりょく"),
    _S("かいひりつ"),
    _S("まほうこうげき"),
    _S("まほうぼうぎょ"),
    _S("まほうかいひりつ"),
    _S("ぶ　き："),
    _S("ぼうぐ："),
    _S("アクセサリ："),
    _S("リミットＢＲＥＡＫレベル"),
    _S(""),
    _S(""),
    _S(""),
    _S(""),
    _S(""),
    _S(""),
    _S(""),
    _S(""),
};
#endif
s32 g_FormPrevList = -1;
s32 g_FormList = -1;
// The portraits on the developers' drive, no longer used
char* g_FormPortraitFiles[14] = {
    "x:\\master\\menu\\data\\cloud.tim",
    "x:\\master\\menu\\data\\barre.tim",
    "x:\\master\\menu\\data\\tifa.tim",
    "x:\\master\\menu\\data\\earith.tim",
    "x:\\master\\menu\\data\\red.tim",
    "x:\\master\\menu\\data\\yufi.tim",
    "x:\\master\\menu\\data\\ketc.tim",
    "x:\\master\\menu\\data\\bins.tim",
    "x:\\master\\menu\\data\\cido.tim",
    "x:\\master\\menu\\data\\pcloud.tim",
    "x:\\master\\menu\\data\\pcefi.tim",
    "x:\\master\\menu\\data\\aya.tim",
    "x:\\master\\menu\\data\\aya.tim",
    "x:\\master\\menu\\data\\choco.tim",
};
MenuRect g_FormTitleWindow = {278, 5, 86, 24};
// Command window widths by column count, left over from the status menu (unused).
s16 g_FormCommandWindowWidths[4] = {60, 104, 152, 192};
MenuRect g_FormWindows[4] = {
    {0, 5, 364, 24},
    {0, 29, 174, 195},
    {174, 29, 190, 56},
    {174, 81, 190, 143},
};
// The command window and gauge colors of the status menu, not used here
MenuRect g_FormCommandWindow[8] = { // unused in the original
    {0, 0, 0, 56},
    {0, 0, 251, 56},
    {0, 0, 69, 56},
};
u8 g_FormGaugeColors[8][3] = { // unused in the original
    {0, 0, 128},
    {128, 0, 128},
    {128, 0, 0},
    {128, 64, 0},
    {128, 128, 0},
    {64, 128, 0},
    {0, 128, 0},
    {0, 128, 128},
};
s32 g_FormPartySize; // members the party must have to leave the menu
OT_TYPE* g_FormOt;
OT_TYPE g_FormOtags[2];
MenuTable g_FormMenuTables[3];
DRAWENV g_FormDrawEnv[2];
DISPENV g_FormDispEnv[2];
u8 g_FormWorkBuffer[4608]; // unused in the original
u8 g_FormReserve[NUM_CHARACTERS];
s32 g_FormPickStep;   // 1 when the first character of a swap is chosen
s32 g_FormStandalone; // opened by a field script, not from the main menu
s32 g_FormViewedChar;
s32 g_FormRequest;
u8 g_FormFirstChar;
u8* g_FormFirstSlot; // entry of the party or of g_FormReserve
u8 g_FormSecondChar;
u8* g_FormSecondSlot;
u8 g_FormWork[16]; // unused in the original
u_long g_FormFontVramBackup[FONT_BACKUP_WORDS * 2];
u_long g_FormAvatarVramBackup[AVATAR_BACKUP_WORDS * 2];
u_long g_FormClutBackup[CLUT_BACKUP_WORDS * 2];
s32 g_FormPickedList;
s32 g_FormBuffer;
s32 g_FormFadeState;
s32 g_FormPickedColumn;
s32 g_FormPickedRow;

static void PlaySfx(u16 id) {
    g_AkaoCmd.opcode = AKAO_PLAY_MENU_SOUND;
    g_AkaoCmd.params[0] = id;
    g_AkaoCmd.params[1] = id;
    AkaoExec();
}

// Darkens the screen by the fade level and moves the level by step. Returns the
// new level, 0 (clear) to 255 (black).
static s32 FormDoFade(s32 step) {
    RECT rect;

    setTile(g_PolyPtr.tile);
    SetSemiTrans(g_PolyPtr.tile, 1);
    g_PolyPtr.tile->x0 = 0;
    g_PolyPtr.tile->y0 = 0;
    g_PolyPtr.tile->w = 384;
    g_PolyPtr.tile->h = 232;
    g_PolyPtr.tile->r0 = g_FormFadeLevel;
    g_PolyPtr.tile->g0 = g_FormFadeLevel;
    g_PolyPtr.tile->b0 = g_FormFadeLevel;
    AddPrim(g_CurrentOT, g_PolyPtr.tile++);
    setRECT(&rect, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(2), &rect);
    g_FormFadeLevel += step;
    if (g_FormFadeLevel < 0) {
        g_FormFadeLevel = 0;
    }
    if (g_FormFadeLevel >= 256) {
        g_FormFadeLevel = 255;
    }
    return g_FormFadeLevel;
}

// Draws the materia slots of a weapon or armor with the materia in them.
static void FormDrawMateriaSlots(s32 x, s32 y, u8* slots, Materia* materia) {
    RECT rect;
    s32 i;

    for (i = 0; i < NUM_MATERIA_ROW; i++) {
        if (slots[i] != SLOT_NONE && (slots[i] == SLOT_LINK_RIGHT || slots[i] == SLOT_GROWTH_LINK_RIGHT)) {
            SysMenuDrawTexturedRect(x + i * 16 - 8, y, 112, 48, 16, 16, 1, 0);
        }
    }
    for (i = 0; i < NUM_MATERIA_ROW; i++) {
        if (slots[i] != SLOT_NONE) {
            if (materia[i].materiaId != MATERIA_NONE) {
                SysMenuDrawTexturedRect(x + i * 16, y, 128, 32, 16, 16,
                                        SysMenuGetMateriaColor(materia[i].materiaId), 1);
            }
            if (slots[i] >= SLOT_GROWTH) {
                SysMenuDrawTexturedRect(x + i * 16, y, 128, 48, 16, 16, 1, 0);
            } else {
                SysMenuDrawTexturedRect(x + i * 16, y, 112, 32, 16, 16, 1, 0);
            }
        }
    }
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(1), NULL);
    setRECT(&rect, x - 2, y, 128, 11);
    SysMenuDrawScrollbarTrack(&rect);
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(0), NULL);
}

static void FormDrawEquipment(s32 x, s32 y) {
    SavePartyMember* party = Savemap.party;
    SavePartyMember* chr;

    chr = &party[g_FormViewedChar];
    SysMenuDrawString(x + 56, y, SysGetItemName(chr->weapon + INV_TYPE_WEAPON_START), TEXT_WHITE);
    SysMenuDrawString(x + 56, y + 32, SysGetItemName(chr->armor | INV_TYPE_ARMOR_START), TEXT_WHITE);
    if (chr->accessory != ACCESSORY_NONE) {
        SysMenuDrawString(x + 56, y + 64, SysGetItemName(chr->accessory + INV_TYPE_ACCESSORY_START), TEXT_WHITE);
    }
#ifdef MENU_LOCALIZED
    SysMenuDrawString(x + 16, y, g_FormStatLabels[FORM_LABEL_EQUIP], TEXT_CYAN);
    SysMenuDrawString(x + 16, y + 32, g_FormStatLabels[FORM_LABEL_EQUIP + 1], TEXT_CYAN);
    SysMenuDrawString(x + 16, y + 64, g_FormStatLabels[FORM_LABEL_EQUIP + 2], TEXT_CYAN);
#else
    SysMenuDraw8widthFont(x + 16, y + 3, g_FormStatLabels[FORM_LABEL_EQUIP], TEXT_CYAN);
    SysMenuDraw8widthFont(x + 16, y + 35, g_FormStatLabels[FORM_LABEL_EQUIP + 1], TEXT_CYAN);
    SysMenuDraw8widthFont(x, y + 67, g_FormStatLabels[FORM_LABEL_EQUIP + 2], TEXT_CYAN);
#endif
    FormDrawMateriaSlots(x + 48, y + 16, g_WeaponTable[chr->weapon].materiaSlot, (Materia*)chr->materia_weapon);
    FormDrawMateriaSlots(x + 48, y + 48, g_ArmorTable[chr->armor].materiaSlot, (Materia*)chr->materia_armor);
}

static void FormDrawExperience(s32 frame) {
    RECT rect;
    s32 charId = g_FormViewedChar;
#ifdef MENU_LOCALIZED
    s32 labelWidth = 32;
#endif

#ifndef MENU_LOCALIZED
    SysMenuDrawString(221, 92, SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_LIMIT, KERNEL_NAME), TEXT_WHITE);
#endif
    SysMenuDrawProgressBar(273, 108, Savemap.party[charId].level_progress_bar, 6, 128, 32, 32);
    SysMenuDrawTexturedRect(272, 107, 136, 8, 64, 8, 7, 0);
    SysMenuDrawTexturedRect(346, 94, 248, 8, 8, 8, 7, 0);
    SysMenuDrawTexturedRect(346, 119, 248, 8, 8, 8, 7, 0);
    SysMenuDrawDigitsWithoutLeadingZeroes(276, 94, Savemap.party[charId].exp, 10, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(276, 119, Savemap.party[charId].exp_to_next_level, 10, TEXT_WHITE);
#ifndef MENU_LOCALIZED
    SysMenuDraw8widthFont(180, 119, SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_NEXT_LEVEL, KERNEL_NAME), TEXT_WHITE);
#endif
    setRECT(&rect, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(1), &rect);
#ifdef MENU_LOCALIZED
    SysMenuDrawString(
        FORM_LABEL_POSITION(labelWidth, SysGetSingleStringWidth(SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_LIMIT, KERNEL_NAME))),
        92, SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_LIMIT, KERNEL_NAME), TEXT_WHITE);
    SysMenuDrawString(
        FORM_LABEL_POSITION(labelWidth, SysGetSingleStringWidth(SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_NEXT_LEVEL, KERNEL_NAME))),
        117, SysKernGetString(KERNEL_TEXT_MENU, MENU_TEXT_NEXT_LEVEL, KERNEL_NAME), TEXT_WHITE);
#endif
}

// Remembers the character under the cursor as the first one to swap.
static void FormSelectFirst(void) {
    s32 member;
    s32 row;
    u16* locked;
    s32 column;
    u8* reserve;
    u8* slot;
    s32 charId;

    switch (g_FormPickedList = g_FormList) {
    case FORM_LIST_PARTY:
        member = g_FormMenuTables[FORM_LIST_PARTY].row;
        locked = &Savemap.phs_locking_mask;
        charId = Savemap.partyID[member];
        if ((*locked >> charId) & 1) {
            PlaySfx(SFX_MENU_BAD);
            return;
        }
        g_FormFirstChar = charId;
        g_FormFirstSlot = &Savemap.partyID[member];
        g_FormPickedRow = member;
        break;
    case FORM_LIST_RESERVE:
        row = g_FormMenuTables[FORM_LIST_RESERVE].row;
        column = g_FormMenuTables[FORM_LIST_RESERVE].column;
        reserve = g_FormReserve;
        slot = &reserve[row * NUM_RESERVE_COLUMNS + column];
        if ((Savemap.phs_locking_mask >> *slot) & 1) {
            PlaySfx(SFX_MENU_BAD);
            return;
        }
        g_FormFirstChar = *slot;
        g_FormFirstSlot = slot;
        g_FormPickedColumn = column;
        g_FormPickedRow = row;
        break;
    }
    g_FormPickStep = 1;
}

// Swaps the first character with the one under the cursor. Choosing the same
// one twice shows the character's status instead.
static void FormSwapWithSecond(void) {
    s32 row;
    u8* reserve;
    u16* locked;
    u8* slot;
    s32 charId;
    s32 i;
    u8 first;

    switch (g_FormList) {
    case FORM_LIST_PARTY:
        row = g_FormMenuTables[FORM_LIST_PARTY].row;
        locked = &Savemap.phs_locking_mask;
        charId = Savemap.partyID[row];
        if ((*locked >> charId) & 1) {
            PlaySfx(SFX_MENU_BAD);
            return;
        }
        g_FormSecondChar = charId;
        g_FormSecondSlot = &Savemap.partyID[row];
        break;
    case FORM_LIST_RESERVE:
        reserve = g_FormReserve;
        slot = &reserve[g_FormMenuTables[FORM_LIST_RESERVE].row * NUM_RESERVE_COLUMNS +
                        g_FormMenuTables[FORM_LIST_RESERVE].column];
        if ((Savemap.phs_locking_mask >> *slot) & 1) {
            PlaySfx(SFX_MENU_BAD);
            return;
        }
        g_FormSecondChar = *slot;
        g_FormSecondSlot = slot;
        break;
    }
    g_FormPickStep = 0;
    if (*g_FormFirstSlot == *g_FormSecondSlot && *g_FormFirstSlot != CHAR_EMPTY) {
        g_FormPrevList = g_FormList;
        g_FormList = FORM_LIST_STATUS;
        g_FormViewedChar = *g_FormSecondSlot;
    }
    first = *g_FormFirstSlot;
    *g_FormFirstSlot = *g_FormSecondSlot;
    *g_FormSecondSlot = first;
    for (i = 0; i < NUM_PARTY; i++) {
        if (Savemap.partyID[i] != CHAR_EMPTY) {
            SysInitPlayerStatFromEquip(i);
            SysInitPlayerStatFromMateria((u8)i);
        }
    }
}

static void FormConfirmSelection(void) {
    switch (g_FormPickStep) {
    case 0:
        FormSelectFirst();
        break;
    case 1:
        FormSwapWithSecond();
        break;
    }
}

// Recomputes the stats of every character (they are calculated in the leader's
// place), loads the portraits and lists the characters outside of the party.
void FORMMENU_Init(s32 standalone) {
    s32 unused[2];
    u8 leader = Savemap.partyID[0];
    s32 i;
    s32 n;

    for (i = 0; i < NUM_CHARACTERS; i++) {
        Savemap.partyID[0] = i;
        SysInitPlayerStatFromEquip(0);
        SysInitPlayerStatFromMateria(0);
    }
    Savemap.partyID[0] = leader;
    SysInitPlayerStatFromEquip(0);
    SysInitPlayerStatFromMateria(0);
    g_FormStandalone = standalone;
    g_FormPickStep = 0;
    if (standalone != 0) {
        SysMenuStoreCharacterClutToRam(g_FormClutBackup);
    }
    DrawSync(0);
    SysMenuStoreAvatarVram(g_FormAvatarVramBackup);
    DrawSync(0);
    SysMenuStoreFontVram(g_FormFontVramBackup);
    DrawSync(0);
    SysMenuLoadAvatars();
    SysMenuSetCursorMovement(&g_FormMenuTables[FORM_LIST_PARTY], 0, 0, 1, 3, 0, 0, 1, 3, 0, 0, 0, 1, 0);
    SysMenuSetCursorMovement(&g_FormMenuTables[FORM_LIST_RESERVE], 0, 0, 3, 3, 0, 0, 3, 3, 0, 0, 0, 0, 0);
    g_FormList = FORM_LIST_PARTY;
    for (i = 0; i < NUM_CHARACTERS; i++) {
        g_FormReserve[i] = CHAR_EMPTY;
    }
    n = 0;
    for (i = 0; i < NUM_CHARACTERS; i++) {
        if (Savemap.partyID[0] != i && Savemap.partyID[1] != i && Savemap.partyID[2] != i &&
            ((Savemap.phs_visibility_mask >> i) & 1)) {
            g_FormReserve[n++] = i;
        }
    }
}

static s32 FormIsPartyComplete(void) {
    s32 i;
    s32 members;

    i = 0;
    members = 0;
    for (; i < NUM_PARTY; i++) {
        if (Savemap.partyID[i] != CHAR_EMPTY) {
            members++;
        }
    }
    if (g_FormStandalone == 0) {
        if (members == NUM_PARTY) {
            return 1;
        }
    } else {
        if (members == g_FormPartySize) {
            return 1;
        }
    }
    return 0;
}

// The portraits of characters 5 to 8 are in the second column of the texture.
#define DRAW_PORTRAIT(x, y, size, charId)                                                                              \
    SysMenuDrawAvatar2(x, y, size, size, (charId) >= 5 ? 48 : 0, ((charId) % 5) * 48, 48, 48, charId, 0);              \
    setRECT(&rect, 0, 0, 255, 255);                                                                                    \
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(3), &rect)

static inline s32 FormReserveX(s32 column) { return column * 48 + 28; }
static inline s32 FormReserveY(s32 row) { return row * 46 + 6; }
static inline s32 FormPartyInfoY(s32 y) { return y + 12; }
static inline s32 FormPartyPortraitY(s32 y) { return y + 8; }

void FORMMENU_Update(s32 frame) {
    s32 unused[2];
    RECT rect;
    s32 k;
    s32 y;
    s32 i;
    s32 j;
    s32 charId;
    s32 cancelled;
    s32 prevColumn;

    cancelled = 0;
    if (g_FormStandalone != 0) {
        if (g_FormFadeState == MENU_FADE_IN) {
            if (FormDoFade(-15) == 0) {
                g_FormFadeState = MENU_FADE_ACTIVE;
            }
        } else if (g_FormFadeState == MENU_FADE_OUT) {
            if (FormDoFade(15) == 255) {
                g_FormFadeState = MENU_FADE_DONE;
            }
        }
    }
    if ((g_FormStandalone != 0 && g_FormFadeState == MENU_FADE_ACTIVE) ||
        (SysMenuGetMenuListState() == MENU_LIST_CLOSED && g_FormStandalone == 0)) {
        prevColumn = g_FormMenuTables[g_FormList].column;
        SysMenuHandleButtons(&g_FormMenuTables[g_FormList]);
        switch (g_FormList) {
        case FORM_LIST_PARTY:
            if (g_Pad0KeysPressed & PAD_CIRCLE) {
                PlaySfx(SFX_MENU_CURSOR_MOVE);
                FormConfirmSelection();
            } else if (g_Pad0KeysPressed & PAD_RIGHT) {
                g_FormList = FORM_LIST_RESERVE;
            } else if ((g_Pad0KeysPressed & PAD_CROSS) && g_FormPickStep != 0) {
                PlaySfx(SFX_MENU_BACK);
                g_FormPickStep = 0;
                cancelled = 1;
            }
            break;
        case FORM_LIST_RESERVE:
            if (g_Pad0KeysPressed & PAD_CIRCLE) {
                PlaySfx(SFX_MENU_CURSOR_MOVE);
                FormConfirmSelection();
            } else if (prevColumn == 0 && (g_Pad0KeysPressed & PAD_LEFT)) {
                g_FormList = FORM_LIST_PARTY;
            }
            if ((g_Pad0KeysPressed & PAD_CROSS) && g_FormPickStep != 0) {
                g_FormPickStep = 0;
                cancelled = 1;
            }
            break;
        case FORM_LIST_STATUS:
            if (g_Pad0KeysPressed & (PAD_CIRCLE | PAD_CROSS)) {
                PlaySfx(SFX_MENU_BACK);
                cancelled = 1;
                g_FormList = g_FormPrevList;
            }
            break;
        }
        if (g_FormStandalone != 0) {
            if (((g_Pad0KeysPressed & PAD_START) || ((g_Pad0KeysPressed & PAD_CROSS) && g_FormPickStep == 0)) &&
                cancelled == 0) {
                if (FormIsPartyComplete()) {
                    PlaySfx(SFX_MENU_CURSOR_MOVE);
                    g_FormFadeState = MENU_FADE_OUT;
                } else {
                    PlaySfx(SFX_MENU_BAD);
                }
            }
        } else if ((g_Pad0KeysPressed & PAD_CROSS) && g_FormPickStep == 0 && cancelled == 0) {
            if (!FormIsPartyComplete()) {
                PlaySfx(SFX_MENU_BAD);
            } else {
                DrawSync(0);
                SysMenuLoadParty();
                g_PartyLimitsPending = 1;
                SysMenuSetMenuListAnimation(MENU_LIST_CLOSE, MENU_FILE_MAIN);
                SysMenuLoadMenuFileById(MENU_FILE_MAIN);
                SysMenuRestoreAvatarVram(g_FormAvatarVramBackup);
                DrawSync(0);
                SysMenuRestoreFontVram(g_FormFontVramBackup);
                DrawSync(0);
                SysMenuLoadCharacterClutFromRam(g_PartyPortraitClut);
                DrawSync(0);
                PlaySfx(SFX_MENU_BACK);
            }
        }
    }
    if (g_FormStandalone != 0) {
        SysMenuDebugMark(0x80);
        SysMenuDrawString(FORM_TITLE_X, 11, g_FormText[FORM_TEXT_TITLE], TEXT_WHITE);
        SysMenuDrawWindow(&g_FormTitleWindow);
        if (frame & 0x80) {
            SysMenuDrawString(16, 11, g_FormText[g_FormPartySize + 1], TEXT_WHITE);
        } else if (g_FormRequest != 0) {
            if (g_FormRequest < 6) {
                SysMenuDrawString(16, 11, g_FormText[FORM_TEXT_SPLIT_TWO], TEXT_WHITE);
            } else {
                SysMenuDrawString(16, 11, g_FormText[FORM_TEXT_SPLIT_THREE], TEXT_WHITE);
            }
        } else {
            SysMenuDrawString(16, 11, g_FormText[FORM_TEXT_PRESS_START], TEXT_WHITE);
        }
    } else {
        SysMenuDrawMenuList(g_MenuRenderBufferIndex);
        SysMenuDrawString(16, 11, g_FormText[FORM_TEXT_MAKE_THREE], TEXT_WHITE);
    }
    if (g_FormPickStep != 0) {
        switch (g_FormPickedList) {
        case FORM_LIST_PARTY:
            if (frame & 2) {
                SysMenuDrawCursor(-3, g_FormWindows[1].y + g_FormPickedRow * 64 + 29);
            }
            break;
        case FORM_LIST_RESERVE:
            if (frame & 2) {
                SysMenuDrawCursor(g_FormPickedColumn * 48 + g_FormWindows[3].x + 9,
                                  g_FormPickedRow * 46 + g_FormWindows[3].y + 25);
            }
            break;
        }
    }
    switch (g_FormList) {
    case FORM_LIST_PARTY:
        SysMenuDrawCursor(0, g_FormWindows[1].y + g_FormMenuTables[FORM_LIST_PARTY].row * 64 + 32);
        break;
    case FORM_LIST_RESERVE:
        SysMenuDrawCursor(g_FormMenuTables[FORM_LIST_RESERVE].column * 48 + g_FormWindows[3].x + 12,
                          g_FormMenuTables[FORM_LIST_RESERVE].row * 46 + g_FormWindows[3].y + 28);
        charId = g_FormReserve[g_FormMenuTables[FORM_LIST_RESERVE].row * NUM_RESERVE_COLUMNS +
                               g_FormMenuTables[FORM_LIST_RESERVE].column];
        if (charId != CHAR_EMPTY) {
            SysMenuDrawCharStatus(g_FormWindows[2].x + 82, g_FormWindows[2].y + 8, charId);
            if (SysMenuGetMenuListState() != MENU_LIST_CLOSE) {
                DRAW_PORTRAIT(g_FormWindows[2].x + 24, g_FormWindows[2].y + 4, 48, charId);
            }
        }
        break;
    case FORM_LIST_STATUS:
        if (g_FormPrevList == FORM_LIST_RESERVE) {
            charId = g_FormReserve[g_FormMenuTables[FORM_LIST_RESERVE].row * NUM_RESERVE_COLUMNS +
                                   g_FormMenuTables[FORM_LIST_RESERVE].column];
            SysMenuDrawCharStatus(g_FormWindows[2].x + 82, g_FormWindows[2].y + 8, charId);
            if (SysMenuGetMenuListState() != MENU_LIST_CLOSE) {
                DRAW_PORTRAIT(g_FormWindows[2].x + 24, g_FormWindows[2].y + 4, 48, charId);
            }
        } else if (frame & 2) {
            SysMenuDrawCursor(0, g_FormWindows[1].y + g_FormMenuTables[FORM_LIST_PARTY].row * 64 + 32);
        }
        FormDrawEquipment(180, 139);
        FormDrawExperience(frame);
        break;
    }
    if (g_FormList != FORM_LIST_STATUS) {
        for (j = 0; j < NUM_RESERVE_ROWS; j++) {
            for (i = 0; i < NUM_RESERVE_COLUMNS; i++) {
                charId = g_FormReserve[j * NUM_RESERVE_COLUMNS + i];
                if (charId != CHAR_EMPTY && SysMenuGetMenuListState() != MENU_LIST_CLOSE) {
                    DRAW_PORTRAIT(g_FormWindows[3].x + FormReserveX(i), g_FormWindows[3].y + FormReserveY(j), 40,
                                  charId);
                }
            }
        }
    }
    for (k = 0; k < NUM_PARTY; k++) {
        if (Savemap.partyID[k] != CHAR_EMPTY) {
            y = k;
            charId = g_BattleCharIdToCharId[Savemap.partyID[k]];
            y <<= 6;
            SysMenuDrawPartyStatus(84, g_FormWindows[1].y + FormPartyInfoY(y), k);
            if (SysMenuGetMenuListState() != MENU_LIST_CLOSE) {
                DRAW_PORTRAIT(20, g_FormWindows[1].y + FormPartyPortraitY(y), 48, charId);
            }
        }
    }
    for (k = 0; k < 4; k++) {
        SysMenuDrawWindow(&g_FormWindows[k]);
    }
}

// Keeps the portrait palettes of the new party and gives the VRAM back.
static void FormRestoreVram(void) {
    SysMenuStoreCharacterClutToRam(g_PartyPortraitClut);
    SysMenuLoadCharacterClutFromRam(g_FormClutBackup);
    SysMenuRestoreAvatarVram(g_FormAvatarVramBackup);
    SysMenuRestoreFontVram(g_FormFontVramBackup);
}

// The party screen a field script opens. request is the number of members to
// choose (0: three); 4 and more also pick the message on the help line.
void FORMMENU_Main(s32 request) {
    u8 clut[0x600];
    s32 i;

    g_FormPartySize = request;
    g_FormRequest = 0;
    if (request == 0) {
        g_FormPartySize = 3;
    } else if (request < 4) {
        g_FormPartySize = request;
    } else {
        g_FormRequest = request;
        request -= 4;
        if (request >= 0) {
            if (request < 4) {
                g_FormPartySize = 3;
            } else if (request == 4) {
                g_FormPartySize = 2;
            }
        }
    }
    SysMenuStoreCharacterClutToRam((u_long*)clut);
    SysMenuLoadCharacterClutFromRam(g_PartyPortraitClut);
    i = 0;
    SysMenuCreateDrawenvDispenv(g_FormDrawEnv, g_FormDispEnv);
    g_FormFadeState = MENU_FADE_IN;
    FORMMENU_Init(1);
    g_FormBuffer = 0;
    while (1) {
        InputUpdateKeyStates();
        SysMenuSetPoly(g_MenuPolyBuffers[g_FormBuffer]);
        g_FormOt = &g_FormOtags[g_FormBuffer];
        ClearOTag(g_FormOt, 1);
        SysMenuSetOtag(g_FormOt);
        FORMMENU_Update(i);
        if (g_FormFadeState == MENU_FADE_DONE) {
            break;
        }
        DrawSync(0);
        VSync(0);
        PutDispEnv(&g_FormDispEnv[g_FormBuffer]);
        PutDrawEnv(&g_FormDrawEnv[g_FormBuffer]);
        DrawOTag(g_FormOt);
        i++;
        g_FormBuffer ^= 1;
    }
    FormRestoreVram();
    SysMenuLoadCharacterClutFromRam((u_long*)clut);
    for (i = 0; i < NUM_PARTY; i++) {
        if (Savemap.partyID[i] != CHAR_EMPTY) {
            SysInitPlayerStatFromEquip(i);
            SysInitPlayerStatFromMateria((u8)i);
        }
    }
    VSync(0);
    PutDispEnv(&g_FormDispEnv[0]);
    PutDrawEnv(&g_FormDrawEnv[0]);
    VSync(0);
    PutDispEnv(&g_FormDispEnv[1]);
    PutDrawEnv(&g_FormDrawEnv[1]);
}
