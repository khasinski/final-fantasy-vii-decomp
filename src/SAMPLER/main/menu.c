//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

// Battle results: exp and AP first, then the gil and the items

#include "main/main_private.h"
#include "main/sysmenu.h"
#include <libetc.h>

#define SCREEN_W 384
#define SCREEN_H 224
#define WINDOW_W 364 // window over the whole width
// g_MenuSlideFrame falls from SLIDE_START to SLIDE_REST and rises again when the windows leave
#define SLIDE_REST 20   // the windows are in place
#define SLIDE_START 100 // the windows are off the screen
#define ROW_H 56        // party member window
#define OT_SIZE 20

// Colours of text and digits: rows from FONT_CLUT_Y and MENU_CLUT_Y
enum {
    COLOR_GREY = 0,
    COLOR_RED = 2,
    COLOR_YELLOW = 6,
    COLOR_WHITE = 7,
};

// g_BattleResultState
enum {
    RESULT_EXP,
    RESULT_EXP_TO_REWARDS,
    RESULT_REWARDS,
    RESULT_FADE_OUT,
    RESULT_LAST_FRAME,
    RESULT_END,
};

// Rows of the rewards table; the ones between are the items
enum { REWARD_ROW_TAKE_ALL = 0, REWARD_ROW_EXIT = 5 };

// Texts of the results, from the battle messages of the kernel
enum {
    RESULT_TEXT_EXP_TOTAL = 9,
    RESULT_TEXT_TITLE_EXP = 16,
    RESULT_TEXT_EXP = 19,
    RESULT_TEXT_AP = 20,
    RESULT_TEXT_TITLE_ITEMS = 21,
    RESULT_TEXT_TITLE_GIL = 22,
    RESULT_TEXT_GIL_WON = 24,
    RESULT_TEXT_GIL = 25,
    RESULT_TEXT_TAKE_ALL = 26,
    RESULT_TEXT_EXIT = 27,
    RESULT_TEXT_TAKEN = 28,
    RESULT_TEXT_NO_ITEMS = 29,
    RESULT_TEXT_LEVEL = 43,
    RESULT_TEXT_NEXT_LEVEL = 44,
};

u8 g_BattleResultDone; // 0xFF at the end

u8 g_BattleResultFrame;

s32 g_MenuRenderBufferIndex;

s16 g_MenuSlideStep;

s16 g_MenuFadeStep;

MenuTable g_RewardMenuTable;

static void SysMenuBattleResultLoop(void);
static void SysMenuFinishBattleResult(void);

u8 g_RewardCursorY[] = {62, 83, 202};
s16 g_BattleResultState = 0;
u8 g_BattleResultCounting = 0;

static s32 g_RewardMenuHasItems;
static s32 s_RewardTimer; // never read
static OT_TYPE* g_MenuOT;
static s16 g_MenuSlideFrame;
static s16 g_MenuFadeLevel;
static s32 s_MenuFadeStep; // unused
static s16 g_BattleResultStarted;
static s32 g_BattleResultFadingIn;
static s32 s_BattleResultTimer; // unused
static s32 s_BattleResultWait;  // unused
static TILE g_MenuFadeTiles[2];
static u8 s_MenuFadeWork[48]; // unused
static DRAWENV g_MenuDrawEnvs[2];
static DISPENV g_MenuDispEnvs[2];
static OT_TYPE g_BattleResultOTs[2][OT_SIZE];

static void SysMenuSound(u16 sound) {
    g_AkaoCmd.opcode = AKAO_PLAY_MENU_SOUND;
    g_AkaoCmd.params[0] = sound;
    g_AkaoCmd.params[1] = sound;
    AkaoExec();
}

static void SysMenuPlaySoundSlot2(u16 sound) {
    g_AkaoCmd.opcode = AKAO_PLAY_SLOT2;
    g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
    g_AkaoCmd.params[1] = sound;
    AkaoExec();
}

void SysMenuRunBattleResult(void) {
    g_MenuSlideFrame = 150;
    g_MenuFadeLevel = 255;
    SysMenuInit();
    SysMenuBattleResultLoop();
}

// One frame of the page with the gil and items won
static void SysMenuUpdateRewards(void) {
    RECT rect;
    MenuRect win;
    s16 i;
    s16 prev;
    s16 dir;
    s32 x;
    s16 y;

    if (g_BattleResultState == RESULT_REWARDS && (g_Pad0KeysPressed & (PAD_CIRCLE | PAD_START)) &&
        g_MenuFadeLevel == 0 && g_RewardMenuTable.row == REWARD_ROW_EXIT) {
        SysMenuSound(SFX_MENU_CURSOR_MOVE);
        if (g_BattleRewards.gil) {
            Savemap.gil += g_BattleRewards.gil;
            g_BattleRewards.gil = 0;
        }
        g_BattleResultState = RESULT_FADE_OUT;
        g_MenuFadeStep = 3;
    }
    g_MenuFadeLevel += g_MenuFadeStep;
    if (g_MenuFadeLevel <= 0 && g_BattleResultState != RESULT_FADE_OUT) {
        g_BattleResultState = RESULT_REWARDS;
        g_MenuFadeLevel = 0;
        if (g_BattleResultFadingIn) {
            g_BattleResultFadingIn = 0;
        }
        if (g_RewardMenuHasItems) {
            prev = g_RewardMenuTable.row;
            SysMenuHandleButtons(&g_RewardMenuTable);
            dir = g_RewardMenuTable.row - prev;
            while (g_RewardMenuTable.row != REWARD_ROW_TAKE_ALL && g_RewardMenuTable.row != REWARD_ROW_EXIT &&
                   g_BattleRewards.items[g_RewardMenuTable.row - 1].id == -1) {
                g_RewardMenuTable.row += dir;
            }
            if (g_Pad0KeysPressed & (g_Pad0KeysPressed & (PAD_CIRCLE | PAD_START))) {
                if (g_RewardMenuTable.row == REWARD_ROW_TAKE_ALL) {
                    SysMenuSound(SFX_MENU_CURSOR_MOVE);
                    for (i = 0; i < LEN(g_BattleRewards.items); i++) {
                        g_BattleRewards.items[i].enabled = 1;
                    }
                    g_RewardMenuTable.row = REWARD_ROW_EXIT;
                } else if (g_RewardMenuTable.row != REWARD_ROW_EXIT) {
                    SysMenuSound(SFX_MENU_CURSOR_MOVE);
                    g_BattleRewards.items[g_RewardMenuTable.row - 1].enabled ^= 1;
                }
            }
        }
        if (g_BattleRewards.gil) {
            g_BattleRewards.gil--;
            Savemap.gil++;
            if (g_BattleResultFrame & 2) {
                SysMenuPlaySoundSlot2(SFX_HID_5_GIL_BIP);
            }
        }
    } else {
        SetTile(&g_MenuFadeTiles[g_MenuRenderBufferIndex]);
        SetSemiTrans(&g_MenuFadeTiles[g_MenuRenderBufferIndex], 1);
        setXY0(&g_MenuFadeTiles[g_MenuRenderBufferIndex], 0, 0);
        setWH(&g_MenuFadeTiles[g_MenuRenderBufferIndex], SCREEN_W, SCREEN_H);
        setRGB0(&g_MenuFadeTiles[g_MenuRenderBufferIndex], g_MenuFadeLevel, g_MenuFadeLevel, g_MenuFadeLevel);
        AddPrim(g_MenuOT, &g_MenuFadeTiles[g_MenuRenderBufferIndex]);
        setRECT(&rect, 0, 0, 256, 256);
        SysMenuSetDrawMode(0, 1, MENU_TPAGE_ABR(2), &rect);
        if (g_MenuFadeLevel >= 256 && g_BattleResultState == RESULT_FADE_OUT) {
            g_MenuFadeLevel = 255;
            g_BattleResultState = RESULT_LAST_FRAME;
        }
    }
    SysMenuDrawTexturedRect(336, 40, 248, 16, 8, 8, 1, 0);
    SysMenuDrawDigitsWithoutLeadingZeroes(287, 40, Savemap.gil, 7, COLOR_WHITE);
    SysMenuDrawTexturedRect(160, 40, 248, 16, 8, 8, 1, 0);
    SysMenuDrawDigitsWithoutLeadingZeroes(111, 40, g_BattleRewards.gil, 7, COLOR_WHITE);
    if (g_RewardMenuHasItems) {
        if (g_RewardMenuTable.row == REWARD_ROW_TAKE_ALL) {
            y = g_RewardCursorY[0];
            x = 0;
        } else if (g_RewardMenuTable.row == REWARD_ROW_EXIT) {
            y = g_RewardCursorY[2];
            x = 0;
        } else {
            x = 20;
            y = g_RewardCursorY[1] + (g_RewardMenuTable.row - 1) * 32;
        }
        SysMenuDrawTexturedRect(x, y, 224, 8, 24, 16, 1, 1);
        for (i = 0; i < LEN(g_BattleRewards.items); i++) {
            if (g_BattleRewards.items[i].id != -1) {
                SysMenuDrawDigitsWithoutLeadingZeroes(156, i * 32 + 85, g_BattleRewards.items[i].quantity, 2,
                                                      g_BattleRewards.items[i].enabled ? COLOR_GREY : COLOR_WHITE);
                if (g_BattleRewards.items[i].enabled) {
                    SysMenuDrawDigitsWithoutLeadingZeroes(332, i * 32 + 85, g_BattleRewards.items[i].quantity, 2,
                                                          COLOR_WHITE);
                }
            }
        }
    }
    setRECT(&rect, 0, 0, 256, 256);
    SysMenuSetDrawMode(0, 1, MENU_TPAGE_ABR(2), &rect);
    SysMenuDrawString(32, 38, SysKernGetString(STRING_BATTLE_MESSAGE, RESULT_TEXT_GIL_WON), COLOR_WHITE);
    SysMenuDrawString(200, 38, SysKernGetString(STRING_BATTLE_MESSAGE, RESULT_TEXT_GIL), COLOR_WHITE);
    if (g_RewardMenuHasItems) {
        SysMenuDrawString(16, 12, SysKernGetString(STRING_BATTLE_MESSAGE, RESULT_TEXT_TITLE_ITEMS), COLOR_WHITE);
        SysMenuDrawString(24, 62, SysKernGetString(STRING_BATTLE_MESSAGE, RESULT_TEXT_TAKE_ALL), COLOR_WHITE);
        SysMenuDrawString(192, 62, SysKernGetString(STRING_BATTLE_MESSAGE, RESULT_TEXT_TAKEN), COLOR_WHITE);
        SysMenuDrawString(24, 202, SysKernGetString(STRING_BATTLE_MESSAGE, RESULT_TEXT_EXIT), COLOR_WHITE);
        for (i = 0; i < LEN(g_BattleRewards.items); i++) {
            if (g_BattleRewards.items[i].id != -1) {
                SysMenuDrawString(48, i * 32 + 83, SysKernGetString(STRING_ITEM, g_BattleRewards.items[i].id),
                                  g_BattleRewards.items[i].enabled ? COLOR_GREY : COLOR_WHITE);
                if (g_BattleRewards.items[i].enabled) {
                    SysMenuDrawString(224, i * 32 + 83, SysKernGetString(STRING_ITEM, g_BattleRewards.items[i].id),
                                      COLOR_WHITE);
                }
            }
        }
    } else {
        SysMenuDrawString(16, 12, SysKernGetString(STRING_BATTLE_MESSAGE, RESULT_TEXT_TITLE_GIL), COLOR_WHITE);
        SysMenuDrawString(24, 62, SysKernGetString(STRING_BATTLE_MESSAGE, RESULT_TEXT_NO_ITEMS), COLOR_WHITE);
    }
    SysMenuSetWindowRect(&win, 0, 0, WINDOW_W, 32);
    SysMenuDrawWindow(&win);
    SysMenuSetWindowRect(&win, 0, 32, 184, 24);
    SysMenuDrawWindow(&win);
    SysMenuSetWindowRect(&win, 176, 32, 188, 24);
    SysMenuDrawWindow(&win);
    if (g_RewardMenuHasItems) {
        SysMenuSetWindowRect(&win, 0, 56, 184, 168);
        SysMenuDrawWindow(&win);
        SysMenuSetWindowRect(&win, 176, 56, 188, 168);
        SysMenuDrawWindow(&win);
    } else {
        SysMenuSetWindowRect(&win, 0, 56, WINDOW_W, 168);
        SysMenuDrawWindow(&win);
    }
}

void SysMenuDrawProgressBar(x, y, w, h, r, g, b)
s16 x, y, w, h;
u8 r, g, b;
{
    SetPolyG4(g_PolyPtr.polyg4);
    SetSemiTrans(g_PolyPtr.polyg4, 1);
    setXY4(g_PolyPtr.polyg4, x, y, x + w, y, x, y + h / 2, x + w, y + h / 2);
    setRGB0(g_PolyPtr.polyg4, r, g, b);
    setRGB1(g_PolyPtr.polyg4, r, g, b);
    setRGB2(g_PolyPtr.polyg4, 128, 128, 128);
    setRGB3(g_PolyPtr.polyg4, 128, 128, 128);
    AddPrim(g_CurrentOT, g_PolyPtr.polyg4);
    g_PolyPtr.polyg4++;

    SetPolyG4(g_PolyPtr.polyg4);
    SetSemiTrans(g_PolyPtr.polyg4, 1);
    setXY4(g_PolyPtr.polyg4, x, y + h / 2, x + w, y + h / 2, x, y + h, x + w, y + h);
    setRGB0(g_PolyPtr.polyg4, r, g, b);
    setRGB1(g_PolyPtr.polyg4, r, g, b);
    setRGB2(g_PolyPtr.polyg4, 0, 0, 0);
    setRGB3(g_PolyPtr.polyg4, 0, 0, 0);
    AddPrim(g_CurrentOT, g_PolyPtr.polyg4++);
}

// One frame of the page with the exp and AP won
static void SysMenuUpdateExpResult(void) {
    RECT rect;
    MenuRect win;
    s16 i;
    s16 y;
    s16 color;

    SysMenuDrawTexturedRect((s16)(344 - g_MenuSlideFrame * 184 / SLIDE_REST), 40, 248, 8, 8, 8, 1, 0);
    SysMenuDrawDigitsWithoutLeadingZeroes(295 - g_MenuSlideFrame * 184 / SLIDE_REST, 40, g_BattleRewards.exp, 7,
                                          COLOR_WHITE);
    SysMenuDrawTexturedRect((s16)(g_MenuSlideFrame * 176 / SLIDE_REST + 160), 40, 248, 8, 8, 8, 1, 0);
    SysMenuDrawDigitsWithoutLeadingZeroes(g_MenuSlideFrame * 176 / SLIDE_REST + 111, 40, g_BattleRewards.ap, 7,
                                          COLOR_WHITE);
    setRECT(&rect, 0, 0, 256, 256);
    SysMenuSetDrawMode(0, 1, GetTPage(0, 1, MENU_TPAGE_X, MENU_TPAGE_Y), &rect);
    SysMenuDrawString(16, 44 - g_MenuSlideFrame * 32 / SLIDE_REST,
                      SysKernGetString(STRING_BATTLE_MESSAGE, RESULT_TEXT_TITLE_EXP), COLOR_WHITE);
    SysMenuDrawString(222 - g_MenuSlideFrame * 184 / SLIDE_REST, 37,
                      SysKernGetString(STRING_BATTLE_MESSAGE, RESULT_TEXT_EXP), COLOR_WHITE);
    SysMenuDrawString(g_MenuSlideFrame * 176 / SLIDE_REST + 48, 38,
                      SysKernGetString(STRING_BATTLE_MESSAGE, RESULT_TEXT_AP), COLOR_WHITE);
    SysMenuSetWindowRect(&win, 0, (s16)(32 - g_MenuSlideFrame * 32 / SLIDE_REST), WINDOW_W, 32);
    SysMenuDrawWindow(&win);
    SysMenuSetWindowRect(&win, (s16)(184 - g_MenuSlideFrame * 184 / SLIDE_REST), 32, 184, 24);
    SysMenuDrawWindow(&win);
    SysMenuSetWindowRect(&win, (s16)(g_MenuSlideFrame * 176 / SLIDE_REST), 32, 188, 24);
    SysMenuDrawWindow(&win);
    for (i = 0; i < NUM_PARTY; i++) {
        if (Savemap.party[Savemap.partyID[i]].hp != 0) {
            if (Savemap.party[Savemap.partyID[i]].hp < Savemap.party[Savemap.partyID[i]].hp_max / 4) {
                color = COLOR_YELLOW;
            } else {
                color = COLOR_WHITE;
            }
        } else {
            color = COLOR_RED;
        }
        y = (i * ROW_H + ROW_H) * g_MenuSlideFrame / SLIDE_REST;
        SysMenuDrawString(226, y + 11, SysKernGetString(STRING_BATTLE_MESSAGE, RESULT_TEXT_EXP_TOTAL), color);
        SysMenuDrawString(88, y + 11, Savemap.party[Savemap.partyID[i]].name, color);
        SysMenuDrawString(111, y + 34, SysKernGetString(STRING_BATTLE_MESSAGE, RESULT_TEXT_LEVEL), color);
        SysMenuDrawString(184, y + 34, SysKernGetString(STRING_BATTLE_MESSAGE, RESULT_TEXT_NEXT_LEVEL), color);
        SysMenuDrawProgressBar(281, y + 25, g_BattleRewards.levels[i].levelProgressBar, 6, 128, 32, 32);
        SysMenuDrawTexturedRect(280, (s16)(y + 24), 136, 8, 64, 8, 7, 0);
        SysMenuDrawTexturedRect(338, (s16)(y + 12), 248, 8, 8, 8, 1, 0);
        SysMenuDrawTexturedRect(338, (s16)(y + 36), 248, 8, 8, 8, 1, 0);
        SysMenuDrawDigitsWithoutLeadingZeroes(288, y + 12, g_BattleRewards.levels[i].xp, 7, color);
        SysMenuDrawDigitsWithoutLeadingZeroes(288, y + 36, g_BattleRewards.levels[i].xpNextLevel, 7, color);
        SysMenuDrawDigitsWithoutLeadingZeroes(145, y + 36, Savemap.party[Savemap.partyID[i]].level, 2, color);
        setRECT(&rect, 0, 0, 256, 256);
        SysMenuSetDrawMode(0, 1, MENU_TPAGE_ABR(1), &rect);
        s_RewardTimer = 100;
        switch (i) {
        case 0:
            SysMenuDrawAvatar(22, y + 4, 48, 48, 0, 104, 48, 48, 14, 0);
            break;
        case 1:
            SysMenuDrawAvatar(22, y + 4, 48, 48, 0, 152, 48, 48, 15, 0);
            break;
        case 2:
            SysMenuDrawAvatar(22, y + 4, 48, 48, 0, 56, 48, 48, 13, 0);
            break;
        }
        setRECT(&rect, 0, 0, 256, 256);
        SysMenuSetDrawMode(0, 1, MENU_TPAGE_ABR(3), &rect);
        SysMenuSetWindowRect(&win, 0, y, WINDOW_W, ROW_H);
        SysMenuDrawWindow(&win);
    }
    if (g_MenuSlideFrame == SLIDE_REST && g_BattleResultCounting && g_Pad0KeysPressed) {
        g_BattleResultFadingIn = 1;
        g_MenuSlideStep = 3;
        g_MenuFadeStep = -3;
        g_BattleResultState = RESULT_EXP_TO_REWARDS;
        g_MenuFadeLevel = 255;
    }
    g_MenuSlideFrame += g_MenuSlideStep;
    if (g_BattleResultState == RESULT_EXP && g_MenuSlideFrame < SLIDE_REST) {
        g_MenuSlideFrame = SLIDE_REST;
        if (g_Pad0KeysPressed) {
            g_BattleResultCounting = 1;
            for (i = 0; i < LEN(g_BattleRewards.items); i++) {
                g_BattleRewards.items[i].enabled = 0;
            }
        }
    }
    if (g_MenuSlideFrame > SLIDE_START) {
        g_MenuSlideFrame = SLIDE_START;
    }
    if (g_BattleResultCounting && SysResultsExpUpdate() && (g_BattleResultFrame & 2)) {
        SysMenuPlaySoundSlot2(SFX_ASCENDING_CHIME);
    }
}

static void SysMenuBattleResultLoop(void) {
    SysMenuInitBattleResult();
    do {
        SysMenuDrawBattleResult();
        if (g_BattleResultStarted == 0) {
            g_BattleResultStarted = 1;
            ResetGraph(1);
            VSync(40);
        }
        DrawSync(0);
        if (g_BattleResultStarted == 0) {
            g_BattleResultStarted = 1;
            ResetGraph(1);
        } else {
            VSync(0);
        }
    } while (g_BattleResultDone != 0xFF);
    SysMenuFinishBattleResult();
}

// One frame of the results; the VSync callback calls it as well
void SysMenuDrawBattleResult(void) {
    RECT rect;

    if (DrawSync(1)) {
        ResetGraph(1);
    }
    PutDispEnv(&g_MenuDispEnvs[g_MenuRenderBufferIndex]);
    PutDrawEnv(&g_MenuDrawEnvs[g_MenuRenderBufferIndex]);
    if (g_BattleResultStarted == 0) {
        g_BattleResultStarted = 1;
        ResetGraph(1);
    } else {
        DrawOTag(g_MenuOT);
    }
    g_MenuRenderBufferIndex ^= 1;
    if (g_BattleResultState == RESULT_END) {
        g_BattleResultDone = 0xFF;
        SysMenuFinishBattleResult();
        g_VSyncRenderMode = VSYNC_RENDER_NONE;
    }
    InputUpdateKeyStates();
    g_MenuOT = g_BattleResultOTs[g_MenuRenderBufferIndex];
    ClearOTag(g_MenuOT, OT_SIZE);
    SysMenuSetPolyBuffer(g_MenuPolyBuffers[g_MenuRenderBufferIndex]);
    SysMenuSetOtag(g_MenuOT);
    switch (g_BattleResultState) {
    case RESULT_EXP:
        SysMenuUpdateExpResult();
        break;
    case RESULT_EXP_TO_REWARDS:
        if (g_MenuSlideFrame == SLIDE_START) {
            SysMenuUpdateRewards();
        } else {
            SysMenuUpdateExpResult();
        }
        break;
    case RESULT_REWARDS:
    case RESULT_FADE_OUT:
        SysMenuUpdateRewards();
        break;
    case RESULT_LAST_FRAME:
        SetTile(&g_MenuFadeTiles[g_MenuRenderBufferIndex]);
        SetSemiTrans(&g_MenuFadeTiles[g_MenuRenderBufferIndex], 1);
        setXY0(&g_MenuFadeTiles[g_MenuRenderBufferIndex], 0, 0);
        setWH(&g_MenuFadeTiles[g_MenuRenderBufferIndex], SCREEN_W, SCREEN_H);
        setRGB0(&g_MenuFadeTiles[g_MenuRenderBufferIndex], g_MenuFadeLevel, g_MenuFadeLevel, g_MenuFadeLevel);
        AddPrim(g_MenuOT, &g_MenuFadeTiles[g_MenuRenderBufferIndex]);
        setRECT(&rect, 0, 0, 256, 256);
        SysMenuSetDrawMode(0, 1, MENU_TPAGE_ABR(2), &rect);
        g_BattleResultState = RESULT_END;
        break;
    }
    g_BattleResultFrame++;
}

void SysMenuInitBattleResult(void) {
    s32 i;
    s32 unused[2];

    s_RewardTimer = 100;
    g_MenuSlideFrame = SLIDE_START;
    g_BattleResultStarted = 0;
    g_MenuRenderBufferIndex = 0;
    g_BattleResultState = RESULT_EXP;
    g_BattleResultCounting = 0;
    g_BattleResultDone = 0;
    g_MenuSlideStep = -3;
    SetDispMask(0);
    ResetGraph(1);
    SetDefDrawEnv(&g_MenuDrawEnvs[0], 0, 0, SCREEN_W, 480);
    g_MenuDrawEnvs[0].dfe = 1;
    g_MenuDrawEnvs[0].isbg = 1;
    PutDrawEnv(&g_MenuDrawEnvs[0]);
    SetDefDrawEnv(&g_MenuDrawEnvs[0], 0, 8, SCREEN_W, SCREEN_H);
    SetDefDrawEnv(&g_MenuDrawEnvs[1], 0, 240, SCREEN_W, SCREEN_H);
    SetDefDispEnv(&g_MenuDispEnvs[0], 0, 232, SCREEN_W, 240);
    SetDefDispEnv(&g_MenuDispEnvs[1], 0, 0, SCREEN_W, 240);
    g_MenuDrawEnvs[0].isbg = g_MenuDrawEnvs[1].isbg = 1;
    g_MenuDrawEnvs[0].dfe = g_MenuDrawEnvs[1].dfe = 1;
    g_MenuDrawEnvs[0].dtd = g_MenuDrawEnvs[1].dtd = 1;
    setRGB0(&g_MenuDrawEnvs[0], 0, 0, 0);
    setRGB0(&g_MenuDrawEnvs[1], 0, 0, 0);
    g_MenuDrawEnvs[0].tpage = g_MenuDrawEnvs[1].tpage = getTPage(0, 1, MENU_TPAGE_X, MENU_TPAGE_Y);
    PutDispEnv(&g_MenuDispEnvs[g_MenuRenderBufferIndex]);
    PutDrawEnv(&g_MenuDrawEnvs[g_MenuRenderBufferIndex]);
    g_MenuOT = g_BattleResultOTs[g_MenuRenderBufferIndex];
    SysMenuInit();
    g_RewardMenuHasItems = 0;
    for (i = 0; i < LEN(g_BattleRewards.items); i++) {
        if (g_BattleRewards.items[i].id != -1) {
            g_RewardMenuHasItems = 1;
        }
    }
    g_RewardMenuTable.column = 0;
    g_RewardMenuTable.row = g_RewardMenuHasItems ? REWARD_ROW_TAKE_ALL : REWARD_ROW_EXIT;
    g_RewardMenuTable.colOffset = 0;
    g_RewardMenuTable.rowOffset = 0;
    g_RewardMenuTable.numColumns = 1;
    g_RewardMenuTable.numRowsPerPage = 6;
    g_RewardMenuTable.numTotalColumns = 1;
    g_RewardMenuTable.numTotalRows = 6;
    g_RewardMenuTable.wrapModeX = WRAP_NONE;
    g_RewardMenuTable.wrapModeY = WRAP_SAME;
    g_RewardMenuTable.scrollAnimX = 0;
    g_RewardMenuTable.scrollAnimY = 0;
    g_RewardMenuTable.scrolling = SCROLL_NONE;
    VSync(40);
    SetDispMask(1);
}

static void SysMenuFinishBattleResult(void) {
    SysAddBattleEarnedItems();
    PutDispEnv(&g_MenuDispEnvs[g_MenuRenderBufferIndex]);
    PutDrawEnv(&g_MenuDrawEnvs[g_MenuRenderBufferIndex]);
}
