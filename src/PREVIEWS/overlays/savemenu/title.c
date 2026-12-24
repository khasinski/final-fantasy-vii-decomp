//! PSYQ=3.3 CC1=2.7.2

#include <libapi.h>
#include "menu/savemenu.h"
#include <libetc.h>

extern SaveHeader g_SaveHeaders[NUM_SAVE_FILES_PER_CARD]; // of the card last read
extern s32 g_SaveSlot;

// g_SaveSlotLabels
typedef enum {
    SLOT_LABEL_HP,
    SLOT_LABEL_MP,
    SLOT_LABEL_LEVEL,
} SaveSlotLabel;

s32 g_TitleFadeBrightness = 255;
StartMenuMode g_MenuStartMode = START_MENU_MODE_SELECT_SLOT;
#ifdef MENU_LOCALIZED
#include "../../../retail/savemenu/labels.inc"
#else
u8 g_SaveLabels[][SAVE_LABEL_SIZE] = {
    _S("ロード"),
    _S("スロットをえらんでください。"),
    _S("ファイルをえらんでください。"),
    _S("ＳＬＯＴ　１"),
    _S("ＳＬＯＴ　２"),
    _S("これでいいですか？"),
    _S("ロードしています。カードをぬかないでください。"),
    _S("セーブしています。カードをぬかないでください。"),
    _S("ＥＭＰＴＹ"),
    _S("ファイル"),
    _S("つづきから"),
    _S("／１５"),
    _S("ファイルをけんさくしています・・・"),
    _S("０１"),
    _S("０２"),
    _S("０３"),
    _S("０４"),
    _S("０５"),
    _S("０６"),
    _S("０７"),
    _S("０８"),
    _S("０９"),
    _S("１０"),
    _S("１１"),
    _S("１２"),
    _S("１３"),
    _S("１４"),
    _S("１５"),
    _S("セーブしました。"),
    _S("セーブできませんでした。"),
    _S("ロードできませんでした。"),
    _S("ファイルがこわれています。"),
    _S("ＮＥＷ　ＧＡＭＥ"),
    _S("ほんとうにセーブしますか？"),
    _S("はい"),
    _S("いいえ"),
#ifdef RETAIL_JP_INT
    _S("この旧ファイルに上\xFD\x68するとＦＦ７インターナショナルでしか"),
    _S("使えなくなります。ほんとうにセーブしますか？"),
#else
    _S(""),
#endif
};
u8 g_SaveFormatStrings[8][30] = {
    _S("しょりかんりょう"),
    _S(""),
    _S(""),
    _S("フォーマットしました。"),
    _S("フォーマットできませんでした。"),
    _S("フォーマットされていません。"),
    _S("フォーマットしますか？"),
    _S("メモリーカードにんしきちゅうです。"),
};
u8 g_SaveErrorStrings[13][30] = {
    _S("メモリーカードがありません。"),
    _S("メモリーカードふりょうです、このカードはつかえません。"),
    _S("べつなメモリーカードとこうかんしてください。"),
    _S("メモリーカードのあきブロックがたりません。"),
    _S("べつなメモリーカードとこうかんするか"),
    _S("１ブロックぶんのセーブデータをけしてください。"),
    _S(""),
    _S(""),
    _S("にんしきできませんでした。"),
    _S("それでもゲームをはじめますか？"),
    _S("『』"),
    _S("『』"),
    _S("『』"),
};
#endif
MenuRect wnd_slot_window_rect[3] = {
    {278, 4, 86, 36},
    {184, 40, 180, 24},
    {0, 0, 364, 64},
};
MenuRect wnd_select_slot_rect = {150, 93, 64, 32};
u8 g_TitleSlotDefault[20] = { // unused in the original
    0, 0, 0, 0, 0, 0, 0, 0, 254, 255, 255, 255, 255, 255, 255, 255, 254, 255, 255, 255,
};
#ifdef MENU_LOCALIZED
#if defined(RETAIL_PAL_FR)
u8 g_SaveLevelLabel[8] = _S("Niveau");
#elif defined(RETAIL_PAL_DE)
u8 g_SaveLevelLabel[8] = _S("Ebene");
#elif defined(RETAIL_PAL_ES)
u8 g_SaveLevelLabel[8] = _S("Nivel");
#else
u8 g_SaveLevelLabel[8] = _S("Level");
#endif
#else
u8 g_SaveSlotLabels[5][0x20] = {
    _S("ＨＰ"), _S("ＭＰ"), _S("レベル"), _S("ＴＩＭＥ"), _S("ＧＩＬ"),
};
#endif
u8 default_window_colors[NUM_MENU_COLOR] = {0, 0, 176, 0, 0, 128, 0, 0, 80, 0, 0, 32};
s32 g_TitleFadeState;
s32 g_TitleBufferIndex;
OT_TYPE* g_TitleActiveOT;
OT_TYPE* g_TitleOrderingTable[2][4];
MenuTable g_TitleMenuTables[10];
DRAWENV g_TitleDrawEnv[2];
DISPENV g_TitleDispEnv[2];
s32 g_TitleScanCount; // write-only, unused in the original
s32 g_TitleTimer;
s32 g_TitleScanInitial;
s32 g_TitleScanFileIndex;
u8 g_TitleWork[8]; // unused in the original

static void PlaySfx(u16 soundId) {
    g_AkaoCmd.opcode = AKAO_PLAY_MENU_SOUND;
    g_AkaoCmd.params[0] = soundId;
    g_AkaoCmd.params[1] = soundId;
    AkaoExec();
}

static s32 TitleDoFade(s32 fadeDirection) {
    RECT rect;

    setTile(g_PolyPtr.tile);
    SetSemiTrans(g_PolyPtr.tile, 1);
    g_PolyPtr.tile->x0 = 0;
    g_PolyPtr.tile->y0 = 0;
    g_PolyPtr.tile->w = 384;
    g_PolyPtr.tile->h = 232;
    g_PolyPtr.tile->r0 = g_TitleFadeBrightness;
    g_PolyPtr.tile->g0 = g_TitleFadeBrightness;
    g_PolyPtr.tile->b0 = g_TitleFadeBrightness;
    AddPrim(g_CurrentOT, g_PolyPtr.tile++);
    setRECT(&rect, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(2), &rect);
    g_TitleFadeBrightness += fadeDirection;
    if (g_TitleFadeBrightness < 0) {
        g_TitleFadeBrightness = 0;
    }
    if (g_TitleFadeBrightness > 255) {
        g_TitleFadeBrightness = 255;
    }
    return g_TitleFadeBrightness;
}

#ifndef RETAIL_JP
static void TitleApplySoundMode(s32 mode) {
    switch (mode) {
    case SOUND_MONO:
        g_AkaoCmd.opcode = AKAO_SET_MONO_MODE;
        g_AkaoCmd.params[0] = AKAO_SET_MONO_MODE;
        g_AkaoCmd.params[1] = AKAO_SET_MONO_MODE;
        break;
    case SOUND_STEREO:
        g_AkaoCmd.opcode = AKAO_SET_STEREO_MODE;
        g_AkaoCmd.params[0] = AKAO_SET_STEREO_MODE;
        g_AkaoCmd.params[1] = AKAO_SET_STEREO_MODE;
        break;
    case SOUND_WIDE:
        g_AkaoCmd.opcode = AKAO_SET_STEREO_CHANNELS;
        g_AkaoCmd.params[0] = AKAO_SET_STEREO_CHANNELS;
        g_AkaoCmd.params[1] = AKAO_SET_STEREO_CHANNELS;
        break;
    }
    AkaoExec();
}
#endif

void SaveHandleScrollCursor(MenuTable* menu) {
    s16 total;

    if (menu->scrolling == 0) {
        if (g_Pad0KeysRepeat & PAD_UP) {
            menu->row--;
            switch (menu->wrapModeY) {
            case 0:
                if (menu->row < 0) {
                    menu->row = 0;
                    if (menu->rowOffset > 0) {
                        menu->rowOffset--;
                        menu->scrollAnimY = -7;
                        menu->scrolling = 1;
                        PlaySfx(SFX_MENU_CURSOR_MOVE);
                    }
                    return;
                }
                break;
            default:
                menu = 0;
                return;
            case 1:
            case 2:
                if (menu->row < 0) {
                    menu->row = menu->numRowsPerPage - 1;
                }
                break;
            }
        } else if (g_Pad0KeysRepeat & PAD_DOWN) {
            menu->row++;
            switch (menu->wrapModeY) {
            case 0:
                if (menu->row >= menu->numRowsPerPage) {
                    menu->row = menu->numRowsPerPage - 1;
                    if (menu->rowOffset < (menu->numTotalRows - menu->numRowsPerPage)) {
                        menu->scrollAnimY = -1;
                        menu->scrolling = 2;
                        PlaySfx(SFX_MENU_CURSOR_MOVE);
                    }
                    return;
                }
                break;
            default:
                menu = 0;
                return;
            case 1:
            case 2:
                if (menu->row >= menu->numRowsPerPage) {
                    menu->row = 0;
                }
                break;
            }
        } else if (g_Pad0KeysRepeat & PAD_LEFT) {
            switch (menu->wrapModeX) {
            case 0:
                menu->column--;
                if (menu->column < 0) {
                    menu->column = 0;
                    return;
                }
                break;
            case 1:
                menu->column--;
                if (menu->column < 0) {
                    menu->column = menu->numColumns - 1;
                }
                break;
            case 2:
                if (menu->column == 0 && menu->row == 0 && menu->rowOffset == 0) {
                    return;
                }
                menu->column--;
                if (menu->column < 0) {
                    menu->column = menu->numColumns - 1;
                    menu->row--;
                    if (menu->row < 0) {
                        menu->row = 0;
                        if (menu->rowOffset > 0) {
                            menu->rowOffset--;
                            menu->scrollAnimY = -7;
                            menu->scrolling = 1;
                        }
                    }
                }
                break;
            default:
                return;
            }
        } else if (g_Pad0KeysRepeat & PAD_RIGHT) {
            switch (menu->wrapModeX) {
            case 0:
                menu->column++;
                if (menu->column >= menu->numColumns) {
                    menu->column = menu->numColumns - 1;
                    return;
                }
                break;
            case 1:
                menu->column++;
                if (menu->column >= menu->numColumns) {
                    menu->column = 0;
                }
                break;
            case 2:
                if (menu->column == menu->numColumns - 1 && menu->row == menu->numRowsPerPage - 1 &&
                    menu->rowOffset == (menu->numTotalRows - menu->numRowsPerPage)) {
                    return;
                }
                menu->column++;
                if (menu->column >= menu->numColumns) {
                    menu->column = 0;
                    if (menu->row >= menu->numColumns) {
                        menu->column = 0;
                    }
                    menu->row++;
                    if (menu->row >= menu->numRowsPerPage) {
                        menu->row = menu->numRowsPerPage - 1;
                        if (menu->rowOffset < (menu->numTotalRows - menu->numRowsPerPage)) {
                            menu->scrollAnimY = -1;
                            menu->scrolling = 2;
                        }
                    }
                }
                break;
            default:
                return;
            }
        } else {
            if (g_Pad0KeysRepeat & PAD_R1) {
                menu->rowOffset += menu->numRowsPerPage;
                if (menu->numTotalRows - menu->numRowsPerPage < menu->rowOffset) {
                    menu->rowOffset = menu->numTotalRows - menu->numRowsPerPage;
                    return;
                }
            } else if (g_Pad0KeysRepeat & PAD_L1) {
                menu->rowOffset -= menu->numRowsPerPage;
                if (menu->rowOffset < 0) {
                    menu->rowOffset = 0;
                    return;
                }
            } else {
                return;
            }
        }
        PlaySfx(SFX_MENU_CURSOR_MOVE);
    } else {
        switch (menu->scrolling) {
        case 1:
            menu->scrollAnimY++;
            if (menu->scrollAnimY == 0) {
                menu->scrolling = 0;
                menu->scrollAnimY = 0;
            }
            break;
        case 2:
            menu->scrollAnimY--;
            if (menu->scrollAnimY == -8) {
                menu->scrolling = 0;
                menu->scrollAnimY = 0;
                menu->rowOffset++;
            }
            break;
        }
    }
}

static void PeekSwCardStatus(void) {
    TestEvent(g_MemcardEvents[0]);
    TestEvent(g_MemcardEvents[1]);
    TestEvent(g_MemcardEvents[2]);
    TestEvent(g_MemcardEvents[3]);
}

static void SavePeekHwCardStatus(void) {
    TestEvent(g_MemcardEvents[4]);
    TestEvent(g_MemcardEvents[5]);
    TestEvent(g_MemcardEvents[6]);
    TestEvent(g_MemcardEvents[7]);
}

static s32 SaveWaitSwCardStatus(void) {
    while (1) {
        if (TestEvent(g_MemcardEvents[0]) == 1) {
            return CARD_EVENT_SUCCESS;
        }
        if (TestEvent(g_MemcardEvents[1]) == 1) {
            return CARD_EVENT_ERROR;
        }
        if (TestEvent(g_MemcardEvents[2]) == 1) {
            return CARD_EVENT_TIMEOUT;
        }
        if (TestEvent(g_MemcardEvents[3]) == 1) {
            return CARD_EVENT_NEW_CARD;
        }
    }
}

static s32 SaveWaitHwCardStatus(void) {
    while (1) {
        if (TestEvent(g_MemcardEvents[4]) == 1) {
            return CARD_EVENT_SUCCESS;
        }
        if (TestEvent(g_MemcardEvents[5]) == 1) {
            return CARD_EVENT_ERROR;
        }
        if (TestEvent(g_MemcardEvents[6]) == 1) {
            return CARD_EVENT_TIMEOUT;
        }
        if (TestEvent(g_MemcardEvents[7]) == 1) {
            return CARD_EVENT_NEW_CARD;
        }
    }
}

// s32 return required for matching codegen (original omitted return type).
static s32 SaveFetchCardStatus(s32 cardId) {
    s32 chan;

    chan = (cardId != 0) * CARD_PORT_STRIDE;
    _card_info(chan);
    switch (SaveWaitSwCardStatus()) {
    case CARD_EVENT_ERROR:
        g_MemCardSlotStatus[cardId][CARD_STATUS_ERROR] = 1;
        return;
    case CARD_EVENT_SUCCESS:
        if (g_MemCardSlotStatus[cardId][CARD_STATUS_INSERTED]) {
            return;
        }
        g_MemCardSlotStatus[cardId][CARD_STATUS_INSERTED] = 1;
        break;
    case CARD_EVENT_TIMEOUT:
        g_MemCardSlotStatus[cardId][CARD_STATUS_INSERTED] = 0;
        g_MemCardSlotStatus[cardId][CARD_STATUS_ERROR] = 0;
        g_MemCardSlotStatus[cardId][CARD_STATUS_UNFORMATTED] = 0;
        return;
    case CARD_EVENT_NEW_CARD:
        SavePeekHwCardStatus();
        _card_clear(chan);
        SaveWaitHwCardStatus();
        break;
    default:
        g_MemCardSlotStatus[cardId][CARD_STATUS_ERROR] = 1;
        return;
    }

    PeekSwCardStatus();
    _card_load(chan);
    switch (SaveWaitSwCardStatus()) {
    case CARD_EVENT_SUCCESS:
        g_MemCardSlotStatus[cardId][CARD_STATUS_UNFORMATTED] = 0;
        break;
    case CARD_EVENT_TIMEOUT:
        g_MemCardSlotStatus[cardId][CARD_STATUS_INSERTED] = 0;
        break;
    case CARD_EVENT_ERROR:
        g_MemCardSlotStatus[cardId][CARD_STATUS_ERROR] = 1;
        break;
    case CARD_EVENT_NEW_CARD:
        g_MemCardSlotStatus[cardId][CARD_STATUS_UNFORMATTED] = 1;
        break;
    default:
        g_MemCardSlotStatus[cardId][CARD_STATUS_ERROR] = 1;
        break;
    }
}

void SaveFetchAllCardStatus(s32 retryCounter) {
    if (!(retryCounter & 0x3F)) {
        SaveFetchCardStatus(CARD_SLOT_1);
        SaveFetchCardStatus(CARD_SLOT_2);
    }
}

s32 SaveFetchHeader(s32 cardId, s32 slotId) {
    s32 saveId;
    s32 i;
    s32 ret;

    for (i = 0; i < SAVE_HEADER_MAX_RETRIES; i++) {
        saveId = slotId;
        if (cardId) {
            saveId |= CARD_PORT_STRIDE;
        }
        if (LoadSaveHeader(saveId) == 0) {
            ret = 0;
            break;
        }
        ret = 1;
    }
    return ret;
}

void SaveDrawSlot(s32 x, s32 y, s32 slotIndex) {
    MenuRect slotRect;
    RECT clipRect;
    s32 i;
    s32 j;
    SaveHeader* save;

    save = SaveGetHeader(slotIndex);
    SysMenuDrawString(192, y + 46, save->place_name, TEXT_WHITE);
    for (i = 0; i < 3; i++) {
        if (save->party_portraits[i] != CHAR_EMPTY) {
            SysMenuDrawAvatar2(22 + i * 52, y + 6, 48, 48, (save->party_portraits[i] >= 5) ? 48 : 0,
                               (save->party_portraits[i] % 5) * 48, 48, 48, save->party_portraits[i], 0);
        }
    }

    setRECT(&clipRect, 0, 0, 255, 255);
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(3), &clipRect);
#ifdef MENU_LOCALIZED
    SysMenuDrawDigitsWithoutLeadingZeroes(SysGetSingleStringWidth(g_SaveLevelLabel) + 194, y + 28, save->leader_level,
                                          2, TEXT_WHITE);
    SysMenuDrawSingleFontLetter(338, y + 12, FONT_TIMES, TEXT_WHITE);
    SysMenuDrawDigitsWithLeadingZeroes(324, y + 11, SysGetHoursFromSeconds(save->time), 2, TEXT_WHITE);
    SysMenuDrawDigitsWithLeadingZeroes(345, y + 11, SysGetMinutesFromSeconds(save->time), 2, TEXT_WHITE);
#ifdef RETAIL_PAL_FR
    SysMenuDrawDigitsWithoutLeadingZeroes(288, y + 25, save->gil, 10, TEXT_WHITE);
#else
    SysMenuDrawDigitsWithoutLeadingZeroes(309, y + 25, save->gil, 7, TEXT_WHITE);
#endif
    setRECT(&clipRect, 0, 0, 256, 256);
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(3), &clipRect);
    SysMenuDrawString(189, y + 26, g_SaveLevelLabel, TEXT_CYAN);
    SysMenuDrawString(184, y + 8, save->leader_name, TEXT_WHITE);
    SysMenuDrawString(284, y + 9, g_MenuLabels[LABEL_TIME], TEXT_WHITE);
    SysMenuDrawString(284, y + 23, g_MenuLabels[LABEL_GIL], TEXT_WHITE);
#else
    SysMenuDebugMark(6);
    SysMenuDraw8widthFont(184, y + 8, save->leader_name, TEXT_WHITE);
    SysMenuDraw8widthFont(236, y + 8, g_SaveSlotLabels[SLOT_LABEL_LEVEL], TEXT_CYAN);
    SysMenuDrawDigitsWithoutLeadingZeroes(262, y + 8, save->leader_level, 2, TEXT_WHITE);
    SysMenuDraw8widthFont(188, y + 20, g_SaveSlotLabels[SLOT_LABEL_HP], TEXT_CYAN);
    SysMenuDrawDigitsWithoutLeadingZeroes(212, y + 20, save->leader_hp, 4, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(244, y + 20, save->leader_hp_max, 4, TEXT_WHITE);
    SysMenuDraw8widthFont(188, y + 30, g_SaveSlotLabels[SLOT_LABEL_MP], TEXT_CYAN);
    SysMenuDrawDigitsWithoutLeadingZeroes(219, y + 30, save->leader_mp, 3, TEXT_WHITE);
    SysMenuDrawDigitsWithoutLeadingZeroes(251, y + 30, save->leader_mp_max, 3, TEXT_WHITE);
    SysMenuDrawTexturedRect(240, y + 20, 216, 0, 4, 8, 1, 0);
    SysMenuDrawTexturedRect(240, y + 30, 216, 0, 4, 8, 1, 0);
    SysMenuDrawSingleFontLetter(338, y + 12, FONT_TIMES, TEXT_WHITE);
    SysMenuDrawDigitsWithLeadingZeroes(324, y + 11, SysGetHoursFromSeconds(save->time), 2, TEXT_WHITE);
    SysMenuDrawDigitsWithLeadingZeroes(345, y + 11, SysGetMinutesFromSeconds(save->time), 2, TEXT_WHITE);
    SysMenuDraw8widthFont(284, y + 12, g_MenuLabels[LABEL_TIME], TEXT_WHITE);
#ifdef RETAIL_JP_INT
    SysMenuDrawDigitsWithoutLeadingZeroes(288, y + 25, save->gil, 10, TEXT_WHITE);
#else
    SysMenuDrawDigitsWithoutLeadingZeroes(309, y + 25, save->gil, 7, TEXT_WHITE);
#endif
    SysMenuDraw8widthFont(284, y + 26, g_MenuLabels[LABEL_GIL], TEXT_WHITE);

    setRECT(&clipRect, 0, 0, 256, 256);
    SysMenuSetDrawMode(0, 1, MENU_TPAGE(3), &clipRect);
#endif
    MENU_SetWindowColors(save->menu_color);

    for (j = 0; j < 3; j++) {
        SysMenuCopyWindowRect(&slotRect, &wnd_slot_window_rect[j]);
        SysMenuMoveWindowRect(&slotRect, 0, y);
        SysMenuDrawWindow(&slotRect);
    }
}

static void TitleInit(void) {
    g_TitleResult = TITLE_RESULT_CONTINUE;
    g_MenuStartMode = START_MENU_MODE_TITLE;
    MENU_SetWindowColors(default_window_colors);
    MENU_LoadTim(buster_tim, 896, 0, 0, 480);
    DrawSync(0);
    SysMenuSetCursorMovement(&g_TitleMenuTables[TITLE_TABLE_TITLE], 0, 1, 1, 2, 0, 0, 1, 2, 0, 0, 0, 1, 0);
    SysMenuStoreCharacterClutToRam(g_SaveCharClutBackup);
    SysMenuStoreAvatarVram(g_SaveAvatarVramBackup);
    SysMenuStoreFontVram(g_SaveFontVramBackup);
    SysMenuLoadAvatars();
    SaveInitCardEvents();
}

#ifdef MENU_LOCALIZED
#define DrawTitleOption SysMenuDrawString
#else
#define DrawTitleOption SysMenuDraw8widthFont
#endif

static s32 TitleUpdate(s32 counter) {
    MenuRect windowRect;
    RECT clipRect;
    s32 slotIndex;
    s32 formatStatus;
    s32 fileSlotId;
    s32 rowIdx;
    s32 blue;
    s32 loadingWidth;
    s32 status;
    s32 red;
    s32 promptWidth;
    s32 visibleSlotCount;
#ifdef TITLE_FIT_SLOTS
    s32 dimension; // window width or cursor y
#endif

    if ((g_MenuStartMode < START_MENU_MODE_CHECKING_FILES || g_MenuStartMode == START_MENU_MODE_TITLE) &&
        g_TitleFadeState != MENU_FADE_OUT && g_TitleFadeState != MENU_FADE_IN) {
        SaveFetchAllCardStatus(counter);
    }
    SysMenuDebugMark(0x80);
    if (g_TitleFadeState == MENU_FADE_IN) {
        if (TitleDoFade(-TITLE_FADE_STEP) == 0) {
            g_TitleFadeState = MENU_FADE_ACTIVE;
        }
    } else if (g_TitleFadeState == MENU_FADE_OUT) {
        if (TitleDoFade(TITLE_FADE_STEP) == 255) {
            g_TitleFadeState = MENU_FADE_DONE;
        }
    }
    SysMenuIsWindowActive();
    switch (g_MenuStartMode) {
    case START_MENU_MODE_SELECT_SLOT:
#ifdef TITLE_FIT_SLOTS
        dimension = SysGetSingleStringWidth(g_SaveLabels[SAVE_STR_SLOT_2]) + 16;
        wnd_select_slot_rect.x = 182 - dimension / 2;
        wnd_select_slot_rect.w = dimension;
#endif
        SysMenuDrawCursor(wnd_select_slot_rect.x - 18,
                          wnd_select_slot_rect.y + 6 + g_TitleMenuTables[TITLE_TABLE_SLOTS].row * 12);
        SysMenuDrawString(10, 11, g_SaveLabels[SAVE_STR_SELECT_SLOT], TEXT_WHITE);
#ifdef MENU_LOCALIZED
        DRAW_CARD_SLOTS(wnd_select_slot_rect, clipRect);
#else
        SysMenuDraw8widthFont(wnd_select_slot_rect.x + 8, wnd_select_slot_rect.y + 6, g_SaveLabels[SAVE_STR_SLOT_1],
                              g_MemCardSlotStatus[CARD_SLOT_1][CARD_STATUS_INSERTED] ? TEXT_WHITE : TEXT_GREY);
        SysMenuDraw8widthFont(wnd_select_slot_rect.x + 8, wnd_select_slot_rect.y + 18, g_SaveLabels[SAVE_STR_SLOT_2],
                              g_MemCardSlotStatus[CARD_SLOT_2][CARD_STATUS_INSERTED] ? TEXT_WHITE : TEXT_GREY);
        setRECT(&clipRect, 0, 0, 256, 256);
        SysMenuSetDrawMode(0, 1, MENU_TPAGE(3), &clipRect);
        SysMenuDrawWindow(&wnd_select_slot_rect);
#endif
        break;
    case START_MENU_MODE_SELECT_FILE:
        if (!g_MemCardSlotStatus[g_TitleMenuTables[TITLE_TABLE_SLOTS].row][CARD_STATUS_INSERTED]) {
            g_MenuStartMode = START_MENU_MODE_SELECT_SLOT;
        } else {
            SysMenuSavePoly();
            SysMenuSetPoly(buster_tim + g_TitleBufferIndex * SAVE_POLY_BUFFER_SIZE);
#ifdef TITLE_FIT_SLOTS
            dimension = (g_TitleMenuTables[TITLE_TABLE_FILES].row * 64) + 56;
            SysMenuDrawCursor(8, dimension);
#else
            SysMenuDrawCursor(8, (g_TitleMenuTables[TITLE_TABLE_FILES].row * 64) + 56);
#endif
            visibleSlotCount = !g_TitleMenuTables[TITLE_TABLE_FILES].scrolling ? 3 : 4;
            for (rowIdx = 0; rowIdx < visibleSlotCount; rowIdx++) {
                if (SaveSlotPresent(rowIdx + g_TitleMenuTables[TITLE_TABLE_FILES].rowOffset)) {
                    SysMenuStoreWindowColor();
                    SaveDrawSlot(0, rowIdx * 64 + 29 + g_TitleMenuTables[TITLE_TABLE_FILES].scrollAnimY * 8,
                                 rowIdx + g_TitleMenuTables[TITLE_TABLE_FILES].rowOffset);
                    SysMenuRestoreWindowColor();
                } else {
                    SysMenuDrawString(50, rowIdx * 64 + 55 + g_TitleMenuTables[TITLE_TABLE_FILES].scrollAnimY * 8,
                                      g_SaveLabels[SAVE_STR_EMPTY], TEXT_YELLOW);
                    SysMenuCopyWindowRect(&windowRect, &wnd_slot_window_rect[2]);
                    SysMenuMoveWindowRect(&windowRect, 0,
                                          rowIdx * 64 + 29 + g_TitleMenuTables[TITLE_TABLE_FILES].scrollAnimY * 8);
                    SysMenuDrawWindow(&windowRect);
                }
            }
            SysMenuDebugMark(0x80);
            setRECT(&clipRect, 0, 29, 364, 195);
            SysMenuSetDrawenv(&g_TitleDrawEnv[g_TitleBufferIndex], &clipRect);
            SysMenuDrawString(10, 11, g_SaveLabels[SAVE_STR_SELECT_FILE], TEXT_WHITE);
#ifdef MENU_LOCALIZED
            SysMenuDrawString(206, 11, g_SaveLabels[SAVE_STR_FILE], TEXT_YELLOW);
            SysMenuDrawString(208 + SysGetSingleStringWidth(g_SaveLabels[SAVE_STR_FILE]), 11,
#else
            SysMenuDrawString(210, 11, g_SaveLabels[SAVE_STR_FILE], TEXT_YELLOW);
            SysMenuDrawString(252, 11,
#endif
                              g_SaveLabels[SAVE_STR_NUMBERS + g_TitleMenuTables[TITLE_TABLE_FILES].row +
                                           g_TitleMenuTables[TITLE_TABLE_FILES].rowOffset],
                              TEXT_WHITE);
            SysMenuSetWindowRect(&windowRect, 200, 5, 78, 24);
            SysMenuDrawWindow(&windowRect);
            SysMenuRestorePoly();
        }
        break;
    case START_MENU_MODE_CHECKING_FILES:
    case START_MENU_MODE_CHECKING_WAIT:
        if (g_MenuStartMode == START_MENU_MODE_CHECKING_FILES) {
            red = 64;
            status = 32;
            blue = 160;
        } else {
            red = 224;
            status = 128;
            blue = 0;
        }
        SysMenuDrawString(10, 11, g_SaveLabels[SAVE_STR_CHECKING_CARD], TEXT_WHITE);
        if (g_TitleScanInitial == 0) {
            SysMenuDrawProgressBar(122, 117, (g_TitleScanFileIndex + 1) * 8, 8, red, status, blue);
            setRECT(&clipRect, 0, 0, 255, 255);
            SysMenuSetDrawMode(0, 1, MENU_TPAGE(1), &clipRect);
        }
        SysMenuSetWindowRect(&windowRect, 112, 109, 140, 24);
        SysMenuDrawWindow(&windowRect);
        break;
    case START_MENU_MODE_LOADING:
        if (g_TitleFadeState != MENU_FADE_OUT) {
            loadingWidth = SysGetSingleStringWidth(g_SaveLabels[SAVE_STR_LOADING]) + 16;
            SysMenuDrawString(190 - loadingWidth / 2, 115, g_SaveLabels[SAVE_STR_LOADING], TEXT_WHITE);
            SysMenuSetWindowRect(&windowRect, 182 - loadingWidth / 2, 109, loadingWidth, 24);
            SysMenuDrawWindow(&windowRect);
        }
        break;
    case START_MENU_MODE_FORMAT_PROMPT:
#ifdef MENU_LOCALIZED
        if (counter & 2) {
            SysMenuDrawCursor(wnd_select_slot_rect.x - 18,
                              wnd_select_slot_rect.y + 6 + g_TitleMenuTables[TITLE_TABLE_SLOTS].row * 12);
        }
        DRAW_CARD_SLOTS(wnd_select_slot_rect, clipRect);
        SysMenuDrawString(10, 11, g_SaveFormatStrings[SAVE_FORMAT_STR_UNFORMATTED], TEXT_WHITE);
        promptWidth = SysGetSingleStringWidth(g_SaveFormatStrings[SAVE_FORMAT_STR_PROMPT]) + 16;
        SysMenuDrawString(190 - promptWidth / 2, wnd_select_slot_rect.h + 99,
                          g_SaveFormatStrings[SAVE_FORMAT_STR_PROMPT], TEXT_WHITE);
        SysMenuDrawString(228 - promptWidth / 2, wnd_select_slot_rect.h + 112, g_SaveLabels[SAVE_STR_YES], TEXT_WHITE);
        SysMenuDrawString(228 - promptWidth / 2, wnd_select_slot_rect.h + 124, g_SaveLabels[SAVE_STR_NO], TEXT_WHITE);
        SysMenuDrawCursor(200 - promptWidth / 2,
                          115 + g_TitleMenuTables[TITLE_TABLE_FORMAT].row * 12 + wnd_select_slot_rect.h);
        SysMenuSetWindowRect(&windowRect, 182 - promptWidth / 2, wnd_select_slot_rect.h + 93, promptWidth, 48);
#else
        SysMenuDrawString(10, 11, g_SaveFormatStrings[SAVE_FORMAT_STR_UNFORMATTED], TEXT_WHITE);
        promptWidth = SysGetSingleStringWidth(g_SaveFormatStrings[SAVE_FORMAT_STR_PROMPT]) + 16;
        SysMenuDrawString(190 - promptWidth / 2, 91, g_SaveFormatStrings[SAVE_FORMAT_STR_PROMPT], TEXT_WHITE);
        SysMenuDrawString(228 - promptWidth / 2, 104, g_SaveLabels[SAVE_STR_YES], TEXT_WHITE);
        SysMenuDrawString(228 - promptWidth / 2, 116, g_SaveLabels[SAVE_STR_NO], TEXT_WHITE);
        SysMenuDrawCursor(200 - promptWidth / 2, 107 + g_TitleMenuTables[TITLE_TABLE_FORMAT].row * 12);
        SysMenuSetWindowRect(&windowRect, 182 - promptWidth / 2, 85, promptWidth, 48);
#endif
        SysMenuDrawWindow(&windowRect);
        break;
    case START_MENU_MODE_TITLE:
        SysMenuDrawCursor(wnd_select_slot_rect.x - 18,
                          wnd_select_slot_rect.y + 6 + g_TitleMenuTables[TITLE_TABLE_TITLE].row * 12);
        DrawTitleOption(wnd_select_slot_rect.x + 8, wnd_select_slot_rect.y + 6, g_SaveLabels[SAVE_STR_NEW_GAME], 7);
        DrawTitleOption(wnd_select_slot_rect.x + 8, wnd_select_slot_rect.y + 18, g_SaveLabels[SAVE_STR_CONTINUE],
                        g_MemCardSlotStatus[CARD_SLOT_1][CARD_STATUS_INSERTED] ||
                                g_MemCardSlotStatus[CARD_SLOT_2][CARD_STATUS_INSERTED]
                            ? 7
                            : 0);
        setRECT(&clipRect, 0, 0, 256, 256);
        SysMenuSetDrawMode(0, 1, MENU_TPAGE(3), &clipRect);
        SetPolyFT4(g_PolyPtr.ft4);
        g_PolyPtr.ft4->r0 = 96;
        g_PolyPtr.ft4->g0 = 96;
        g_PolyPtr.ft4->b0 = 96;
        g_PolyPtr.ft4->x0 = 111;
        g_PolyPtr.ft4->y0 = 84;
        g_PolyPtr.ft4->x1 = 281;
        g_PolyPtr.ft4->y1 = 84;
        g_PolyPtr.ft4->x2 = 111;
        g_PolyPtr.ft4->y2 = 234;
        g_PolyPtr.ft4->x3 = 281;
        g_PolyPtr.ft4->y3 = 234;
        g_PolyPtr.ft4->u0 = 0;
        g_PolyPtr.ft4->v0 = 0;
        g_PolyPtr.ft4->u1 = 150;
        g_PolyPtr.ft4->v1 = 0;
        g_PolyPtr.ft4->u2 = 0;
        g_PolyPtr.ft4->v2 = 150;
        g_PolyPtr.ft4->u3 = 150;
        g_PolyPtr.ft4->v3 = 150;
        g_PolyPtr.ft4->clut = GetClut(0, 480);
        g_PolyPtr.ft4->tpage = GetTPage(1, 0, 896, 0);
        AddPrim(g_CurrentOT, g_PolyPtr.ft4);
        g_PolyPtr.ft4++;
        break;
    }
    if (g_MenuStartMode != START_MENU_MODE_TITLE) {
        SysMenuDrawString(294, 11, g_SaveLabels[SAVE_STR_LOAD], TEXT_WHITE);
        SysMenuSetWindowRect(&windowRect, 278, 5, 86, 24);
        SysMenuDrawWindow(&windowRect);
        SysMenuSetWindowRect(&windowRect, 0, 5, 364, 24);
        SysMenuDrawWindow(&windowRect);
    }
    if (!(u8)SysMenuIsWindowActive() && g_TitleFadeState == MENU_FADE_ACTIVE) {
        switch (g_MenuStartMode) {
        case START_MENU_MODE_SELECT_SLOT:
            if (g_Pad0KeysPressed & PAD_CIRCLE) {
                slotIndex = g_TitleMenuTables[TITLE_TABLE_SLOTS].row;
                if (slotIndex >= NUM_CARD_SLOTS) {
                    break;
                }
                if (slotIndex < 0) {
                    break;
                }
                if (g_MemCardSlotStatus[slotIndex][CARD_STATUS_INSERTED]) {
                    PlaySfx(SFX_MENU_CURSOR_MOVE);
                    if (g_MemCardSlotStatus[g_TitleMenuTables[TITLE_TABLE_SLOTS].row][CARD_STATUS_UNFORMATTED]) {
                        g_MenuStartMode = START_MENU_MODE_FORMAT_PROMPT;
                        SysMenuSetCursorMovement(&g_TitleMenuTables[TITLE_TABLE_FORMAT], 0, 1, 1, 2, 0, 0, 1, 2, 0, 0,
                                                 0, 1, 0);
                    } else {
                        g_TitleTimer = TITLE_TRANSITION_DELAY;
                        g_MenuStartMode = START_MENU_MODE_CHECKING_FILES;
                        g_TitleScanFileIndex = 0;
                        g_TitleScanCount = 0;
                        g_SaveSlotMask = 0;
                        g_TitleScanInitial = 1;
                        SysMenuSetCursorMovement(&g_TitleMenuTables[TITLE_TABLE_FILES], 0, 0, 1, 3, 0, 0, 1,
                                                 NUM_SAVE_FILES_PER_CARD, 0, 0, 0, 0, 0);
                    }
                } else {
                    PlaySfx(SFX_MENU_BAD);
                    SysMenuRequestAddWindow(g_SaveErrorStrings[SAVE_ERROR_STR_NO_CARD], 7);
                }
            } else if (g_Pad0KeysPressed & PAD_CROSS) {
                PlaySfx(SFX_MENU_BACK);
                g_MenuStartMode = START_MENU_MODE_TITLE;
            } else {
                SysMenuHandleButtons(&g_TitleMenuTables[TITLE_TABLE_SLOTS]);
            }
            break;
        case START_MENU_MODE_SELECT_FILE:
            status = g_TitleMenuTables[TITLE_TABLE_FILES].scrollAnimY;
            SaveHandleScrollCursor(&g_TitleMenuTables[TITLE_TABLE_FILES]);
            if (!g_TitleMenuTables[TITLE_TABLE_FILES].scrollAnimY && !status) {
                if (g_Pad0KeysPressed & PAD_CIRCLE) {
                    if (SaveSlotPresent(g_TitleMenuTables[TITLE_TABLE_FILES].row +
                                 g_TitleMenuTables[TITLE_TABLE_FILES].rowOffset)) {
                        PlaySfx(SFX_MENU_CURSOR_MOVE);
                        g_MenuStartMode = START_MENU_MODE_LOADING;
                        g_TitleTimer = TITLE_TRANSITION_DELAY;
                    } else {
                        PlaySfx(SFX_MENU_BAD);
                    }
                } else if (g_Pad0KeysPressed & PAD_CROSS) {
                    PlaySfx(SFX_MENU_BACK);
                    g_MenuStartMode = START_MENU_MODE_SELECT_SLOT;
                }
            }
            break;
        case START_MENU_MODE_CHECKING_FILES:
            if (g_TitleTimer == 0) {
                if (g_TitleScanInitial) {
                    g_TitleTimer = 0;
                    g_TitleScanInitial = 0;
                    g_SaveSlotMask = GetSaveSlotMask(g_TitleMenuTables[TITLE_TABLE_SLOTS].row);
                } else {
                    if (SaveSlotPresent(g_TitleScanFileIndex)) {
                        status = SaveFetchHeader(g_TitleMenuTables[TITLE_TABLE_SLOTS].row, g_TitleScanFileIndex);
                    } else {
                        status = 0;
                    }
                    g_TitleScanFileIndex++;
                    if (status) {
                        g_MenuStartMode = START_MENU_MODE_SELECT_SLOT;
                        SysMenuRequestAddWindow(g_SaveErrorStrings[SAVE_ERROR_STR_UNREADABLE], 2);
                        PlaySfx(SFX_MENU_BAD);
                    }
                    if (g_TitleScanFileIndex == NUM_SAVE_FILES_PER_CARD) {
                        g_TitleScanFileIndex = NUM_SAVE_FILES_PER_CARD - 1;
                        g_MenuStartMode = START_MENU_MODE_CHECKING_WAIT;
                        g_TitleTimer = TITLE_TRANSITION_DELAY;
                        PlaySfx(SFX_MENU_CONFIRMED);
                    }
                }
            } else {
                g_TitleTimer--;
            }
            break;
        case START_MENU_MODE_CHECKING_WAIT:
            if (g_TitleTimer == 0) {
                g_MenuStartMode = START_MENU_MODE_SELECT_FILE;
            }
            g_TitleTimer--;
            break;
        case START_MENU_MODE_LOADING:
            if (g_TitleTimer != 0) {
                g_TitleTimer--;
                break;
            }
            g_SavemapBusy = 1;
            fileSlotId = g_TitleMenuTables[TITLE_TABLE_FILES].row + g_TitleMenuTables[TITLE_TABLE_FILES].rowOffset;
            if (g_TitleMenuTables[TITLE_TABLE_SLOTS].row) {
                fileSlotId |= CARD_PORT_STRIDE;
            }
            status = (s16)LoadSaveFile(fileSlotId);
            if (status == 0) {
                if (Savemap.header.checksum != SaveCalcChecksum(sizeof(SaveWork) - 4, &Savemap.header.leader_level)) {
                    g_MenuStartMode = START_MENU_MODE_SELECT_FILE;
                    PlaySfx(SFX_MENU_BAD);
                    SysMenuRequestAddWindow(g_SaveLabels[SAVE_STR_FILE_RUINED], 0);
                } else {
                    PlaySfx(SFX_MEMCARD_LOADED);
                    g_TitleFadeState = MENU_FADE_OUT;
#ifndef RETAIL_JP
                    TitleApplySoundMode(CONFIG_SOUND(Savemap.config));
#endif
                }
            } else {
                g_MenuStartMode = START_MENU_MODE_SELECT_FILE;
                PlaySfx(SFX_MENU_BAD);
                // Original bug: shows "/15" instead of SAVE_STR_COULD_NOT_LOAD and passes status (1 or 2) as colour.
                SysMenuRequestAddWindow(g_SaveLabels[SAVE_STR_OF_15], status);
            }
            g_SavemapBusy = 0;
            break;
        case START_MENU_MODE_FORMAT_PROMPT:
            SysMenuHandleButtons(&g_TitleMenuTables[TITLE_TABLE_FORMAT]);
            if (g_Pad0KeysPressed & PAD_CIRCLE) {
                if (g_TitleMenuTables[TITLE_TABLE_FORMAT].row == FORMAT_OPTION_YES) {
                    if (g_TitleMenuTables[TITLE_TABLE_SLOTS].row) {
                        formatStatus = format("bu10:");
                    } else {
                        formatStatus = format("bu00:");
                    }
                    g_MenuStartMode = START_MENU_MODE_SELECT_SLOT;
                    if (formatStatus == 1) {
                        g_MemCardSlotStatus[g_TitleMenuTables[TITLE_TABLE_SLOTS].row][CARD_STATUS_UNFORMATTED] = 0;
                        SysMenuRequestAddWindow(g_SaveFormatStrings[SAVE_FORMAT_STR_DONE], 7);
                        PlaySfx(SFX_MEMCARD_LOADED);
                    } else {
                        SysMenuRequestAddWindow(g_SaveFormatStrings[SAVE_FORMAT_STR_FAILED], 7);
                        PlaySfx(SFX_MENU_BAD);
                    }
                } else {
                    g_MenuStartMode = START_MENU_MODE_SELECT_SLOT;
                    PlaySfx(SFX_MENU_BACK);
                }
            } else if (g_Pad0KeysPressed & PAD_CROSS) {
                g_MenuStartMode = START_MENU_MODE_SELECT_SLOT;
                PlaySfx(SFX_MENU_BACK);
            }
            break;
        case START_MENU_MODE_TITLE:
            if (g_Pad0KeysPressed & PAD_CIRCLE) {
                switch (g_TitleMenuTables[TITLE_TABLE_TITLE].row) {
                case TITLE_OPTION_NEW_GAME:
                    PlaySfx(SFX_MEMCARD_LOADED);
                    g_TitleResult = TITLE_RESULT_NEW_GAME;
                    g_TitleFadeState = MENU_FADE_OUT;
                    break;
                case TITLE_OPTION_CONTINUE:
                    if (g_MemCardSlotStatus[CARD_SLOT_1][CARD_STATUS_INSERTED] ||
                        g_MemCardSlotStatus[CARD_SLOT_2][CARD_STATUS_INSERTED]) {
                        PlaySfx(SFX_MENU_CURSOR_MOVE);
                        SysMenuSetCursorMovement(&g_TitleMenuTables[TITLE_TABLE_SLOTS], 0, 0, 1, 2, 0, 0, 1, 2, 0, 0, 0,
                                                 1, 0);
                        g_MenuStartMode = START_MENU_MODE_SELECT_SLOT;
                    } else {
                        PlaySfx(SFX_MENU_BAD);
                    }
                    break;
                }
            } else {
                SysMenuHandleButtons(&g_TitleMenuTables[TITLE_TABLE_TITLE]);
            }
            break;
        }
    }
    return g_TitleResult;
}

static void TitleCleanup(void) {
    SysMenuLoadPartyPortraits();
    SysMenuStoreCharacterClutToRam(g_PartyPortraitClut);
    SysMenuLoadCharacterClutFromRam(g_SaveCharClutBackup);
    SysMenuRestoreAvatarVram(g_SaveAvatarVramBackup);
    SysMenuRestoreFontVram(g_SaveFontVramBackup);
    SaveCleanupCardEvents();
    PutDispEnv(g_TitleDispEnv);
    PutDrawEnv(g_TitleDrawEnv);
}

s32 SAVEMENU_Title(void) {
    s32 i;
    s32 ret;

    SysMenuCreateDrawenvDispenv(g_TitleDrawEnv, g_TitleDispEnv);
    g_TitleFadeState = MENU_FADE_IN;
    TitleInit();
    g_TitleBufferIndex = 0;
    for (i = 0;; i++) {
        InputUpdateKeyStates();
        SysMenuSetPoly(g_MenuPolyBuffers[g_TitleBufferIndex]);
        g_TitleActiveOT = g_TitleOrderingTable[g_TitleBufferIndex];
        ClearOTag(g_TitleActiveOT, 1);
        SysMenuSetOtag(g_TitleActiveOT);
        SysMenuDrawAddWindow();
        ret = TitleUpdate(i);
        if (g_TitleFadeState == MENU_FADE_DONE) {
            break;
        }
        DrawSync(0);
        VSync(0);
        PutDispEnv(&g_TitleDispEnv[g_TitleBufferIndex]);
        PutDrawEnv(&g_TitleDrawEnv[g_TitleBufferIndex]);
        DrawOTag(g_TitleActiveOT);
        g_TitleBufferIndex ^= 1;
    }
    TitleCleanup();
    VSync(0);
    PutDispEnv(&g_TitleDispEnv[1]);
    PutDrawEnv(&g_TitleDrawEnv[1]);
    for (i = 0; i < NUM_PARTY; i++) {
        if (Savemap.partyID[i] != CHAR_EMPTY) {
            SysInitPlayerStatFromEquip(i);
            SysInitPlayerStatFromMateria((u8)i);
        }
    }
    SysCalcTotalLureGilPreempVal();
    return ret;
}
