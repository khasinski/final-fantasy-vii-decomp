//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

// Drawing for the menus and the dialog windows: sprites, text, windows and digits

#include "main/main_private.h"
#include "main/sysmenu.h"

#define NUM_MENU 32
#define NUM_MAIN_MENU_ROW 10

#define DIALOG_TEXT_X 8
#define DIALOG_LINE_HEIGHT 16

#define SCROLL_FRAMES 4

// g_MenuStates; only the open menus are updated and drawn
enum { MENU_CLOSED, MENU_STATE_1, MENU_OPEN, MENU_STATE_3, MENU_STATE_4 };

Gpu g_PolyPtr;
OT_TYPE* g_CurrentOT;

MenuTable s_MainMenuTable;

void (*s_MenuOpenFuncs[28])() = {
    SysMenuInitMainMenu, SysMenuOpenNoop, SysMenuOpenNoop, SysMenuOpenNoop, SysMenuOpenNoop, SysMenuOpenNoop,
    SysMenuOpenNoop, SysMenuOpenNoop, SysMenuOpenNoop, SysMenuOpenNoop, SysMenuOpenNoop, SysMenuOpenNoop,
    SysMenuOpenNoop, SysMenuOpenNoop, SysMenuOpenNoop, SysMenuOpenNoop, SysMenuOpenNoop, SysMenuOpenNoop,
    SysMenuOpenNoop, SysMenuOpenNoop, SysMenuOpenNoop, SysMenuOpenNoop, SysMenuOpenNoop, SysMenuOpenNoop,
    SysMenuOpenNoop, SysMenuOpenNoop, SysMenuOpenNoop, SysMenuOpenNoop,
};
void (*s_MenuUpdateFuncs[28])(void) = {
    SysMenuUpdateMainMenu, SysMenuUpdateNoop, SysMenuUpdateNoop, SysMenuUpdateNoop, SysMenuUpdateNoop,
    SysMenuUpdateNoop, SysMenuUpdateNoop, SysMenuUpdateNoop, SysMenuUpdateNoop, SysMenuUpdateNoop, SysMenuUpdateNoop,
    SysMenuUpdateNoop, SysMenuUpdateNoop, SysMenuUpdateNoop, SysMenuUpdateNoop, SysMenuUpdateNoop, SysMenuUpdateNoop,
    SysMenuUpdateNoop, SysMenuUpdateNoop, SysMenuUpdateNoop, SysMenuUpdateNoop, SysMenuUpdateNoop, SysMenuUpdateNoop,
    SysMenuUpdateNoop, SysMenuUpdateNoop, SysMenuUpdateNoop, SysMenuUpdateNoop, SysMenuUpdateNoop,
};
void (*s_MenuCloseFuncs[28])() = {
    SysMenuCloseNoop, SysMenuCloseNoop, SysMenuCloseNoop, SysMenuCloseNoop, SysMenuCloseNoop, SysMenuCloseNoop,
    SysMenuCloseNoop, SysMenuCloseNoop, SysMenuCloseNoop, SysMenuCloseNoop, SysMenuCloseNoop, SysMenuCloseNoop,
    SysMenuCloseNoop, SysMenuCloseNoop, SysMenuCloseNoop, SysMenuCloseNoop, SysMenuCloseNoop, SysMenuCloseNoop,
    SysMenuCloseNoop, SysMenuCloseNoop, SysMenuCloseNoop, SysMenuCloseNoop, SysMenuCloseNoop, SysMenuCloseNoop,
    SysMenuCloseNoop, SysMenuCloseNoop, SysMenuCloseNoop, SysMenuCloseNoop,
};
// Unused in the original
u8 s_CharacterNames[11][20] = {
    _S(""),
    _S("クラウド"),
    _S("エアリス"),
    _S("バレット"),
    _S("ティファ"),
    _S("レッド\xB1\xB3"),
    _S("ケットシー"),
    _S("ユフィ"),
    _S("シド"),
    _S("ビンセント"),
    _S("ギル"),
};
u8 s_MainMenuTexts[19][20] = {
    _S("アイテム"),
    _S("魔法"),
    _S("\xF0\x0A\xF0\x0B"),
    _S("マテリア"),
    _S("\xF0\x0C\xF0\x0D"),
    _S("ステータス"),
    _S("リミット\xF0\x0E"),
    _S("コンフィグ"),
    _S("ビギナー"),
    _S("セーブ"),
    _S("ストック"),
    _S("ヘルプ"),
    _S(""),
    _S(""),
    _S(""),
    _S(""),
    _S(""),
    _S(""),
    _S(""),
};
// This and the next are unused in the original
u8 s_EnemySkillNames[72][20] = {
    _S("しのせんこく"),
    _S("しのルーレット"),
    _S("だいかいしょう"),
    _S("アクアブレス"),
    _S("エアロガ"),
    _S("はりせんぼん"),
    _S("マイティガード"),
    _S("リベンジブラスト"),
    _S("ホワイトウィンド"),
    _S("レベル\x9Eデス"),
    _S("レベル\x9Cフレア"),
    _S("レベル\xA0コンフュ"),
    _S("リフレク\x9E\x9E\x9E\x9E"),
    _S("レベル\x9Eホーリー"),
    _S("ほすうダメージ"),
    _S("フォースフィルド"),
    _S("かいおんぱ"),
    _S("くさいいき"),
    _S("ゆうごう"),
    _S("はもん"),
    _S("いしつぶて"),
    _S("クェーサー"),
    _S("グランドトライン"),
    _S("じばく"),
    _S("しのせんこく"),
    _S("しのルーレット"),
    _S("だいかいしょう"),
    _S("アクアブレス"),
    _S("エアロガ"),
    _S("はりせんぼん"),
    _S("マイティガード"),
    _S("リベンジブラスト"),
    _S("ホワイトウィンド"),
    _S("レベル\x9Eデス"),
    _S("レベル\x9Cフレア"),
    _S("レベル\xA0コンフュ"),
    _S("リフレク\x9E\x9E\x9E\x9E"),
    _S("レベル\x9Eホーリー"),
    _S("ほすうダメージ"),
    _S("フォースフィルド"),
    _S("かいおんぱ"),
    _S("くさいいき"),
    _S("ゆうごう"),
    _S("はもん"),
    _S("いしつぶて"),
    _S("クェーサー"),
    _S("グランドトライン"),
    _S("じばく"),
    _S("しのせんこく"),
    _S("しのルーレット"),
    _S("だいかいしょう"),
    _S("アクアブレス"),
    _S("エアロガ"),
    _S("はりせんぼん"),
    _S("マイティガード"),
    _S("リベンジブラスト"),
    _S("ホワイトウィンド"),
    _S("レベル\x9Eデス"),
    _S("レベル\x9Cフレア"),
    _S("レベル\xA0コンフュ"),
    _S("リフレク\x9E\x9E\x9E\x9E"),
    _S("レベル\x9Eホーリー"),
    _S("ほすうダメージ"),
    _S("フォースフィルド"),
    _S("かいおんぱ"),
    _S("くさいいき"),
    _S("ゆうごう"),
    _S("はもん"),
    _S("いしつぶて"),
    _S("クェーサー"),
    _S("グランドトライン"),
    _S("じばく"),
};
u8 s_SummonNames[64][20] = {
    _S("ナイツオブランド"),
    _S("チョコボモーグリ"),
    _S("バハムート"),
    _S("プチムート"),
    _S("ギガムート"),
    _S("チョコボ"),
    _S("シルドラ"),
    _S("リバイアサン"),
    _S("やまだ"),
    _S("ぽチ"),
    _S("オーディーン"),
    _S("イフリート"),
    _S("ち\xA7こ"),
    _S("ホイミン"),
    _S("バッツ"),
    _S("レッド\xA5サーティーン"),
    _S("ナイツオブランド"),
    _S("チョコボモーグリ"),
    _S("バハムート"),
    _S("プチムート"),
    _S("ギガムート"),
    _S("チョコボ"),
    _S("シルドラ"),
    _S("リバイアサン"),
    _S("やまだ"),
    _S("ぽチ"),
    _S("オーディーン"),
    _S("イフリート"),
    _S("ち\xA7こ"),
    _S("ホイミン"),
    _S("バッツ"),
    _S("レッド\xA5サーティーン"),
    _S("ナイツオブランド"),
    _S("チョコボモーグリ"),
    _S("バハムート"),
    _S("プチムート"),
    _S("ギガムート"),
    _S("チョコボ"),
    _S("シルドラ"),
    _S("リバイアサン"),
    _S("やまだ"),
    _S("ぽチ"),
    _S("オーディーン"),
    _S("イフリート"),
    _S("ち\xA7こ"),
    _S("ホイミン"),
    _S("バッツ"),
    _S("レッド\xA5サーティーン"),
    _S("ナイツオブランド"),
    _S("チョコボモーグリ"),
    _S("バハムート"),
    _S("プチムート"),
    _S("ギガムート"),
    _S("チョコボ"),
    _S("シルドラ"),
    _S("リバイアサン"),
    _S("やまだ"),
    _S("ぽチ"),
    _S("オーディーン"),
    _S("イフリート"),
    _S("ち\xA7こ"),
    _S("ホイミン"),
    _S("バッツ"),
    _S("レッド\xA5サーティーン"),
};
s16 s_MenuCounter = 0; // cleared on every update, never read
s16 g_MenuMaxStringLength = 128;
s16 s_MainMenuCursorX = 160;
s16 s_MainMenuCursorY = 120;
// Unused
DVECTOR g_MenuGridSize = {2, 1};
DVECTOR g_MenuGridMargin = {6, 6};
DVECTOR g_MenuGridStep = {1, 1};
s32 g_MenuGridSelected = 0;

MenuRect s_MainMenuWindow = {200, 16, 80, 90};
s16 s_DialogColor = TEXT_WHITE;
s16 s_DialogBlink = 0;
s16 s_DialogRainbow = 0;
s16 s_DialogFrame = 0;     // animates blinking and rainbow text
s16 s_DialogCharsLeft = 0; // characters still to draw while the text is typed out

static void* s_MenuBuffer; // never read
static u8 g_MenuStates[NUM_MENU];

// Unused in the original
void SysMenuLoadTim(u_long* addr) {
    TIM_IMAGE tim;

    OpenTIM(addr);
    while (ReadTIM(&tim)) {
        if (tim.caddr) {
            LoadImage(tim.crect, tim.caddr);
        }
        if (tim.paddr) {
            LoadImage(tim.prect, tim.paddr);
        }
    }
}

void SysMenuInit(void) {
    u8 buffer[2][0x8C00];
    s16 i;

    for (i = 0; i < NUM_MENU; i++) {
        g_MenuStates[i] = MENU_CLOSED;
    }
    s_MenuBuffer = buffer; // original bug: a local array
}

void SysMenuSetPoly(void* prim) { g_PolyPtr.poly = prim; }

void SysMenuSetOtag(OT_TYPE* ot) { g_CurrentOT = ot; }

void SysMenuInitMainMenu(void) {
    s_MainMenuTable.column = 0;
    s_MainMenuTable.row = 0;
    s_MainMenuTable.numColumns = 1;
    s_MainMenuTable.numRowsPerPage = 3;
    s_MainMenuTable.colOffset = 0;
    s_MainMenuTable.rowOffset = 0;
    s_MainMenuTable.numTotalColumns = 1;
    s_MainMenuTable.numTotalRows = 3;
    s_MainMenuTable.wrapModeX = WRAP_NONE;
    s_MainMenuTable.wrapModeY = WRAP_SAME;
    s_MainMenuTable.scrollAnimX = 0;
    s_MainMenuTable.scrollAnimY = 0;
    s_MainMenuTable.scrolling = SCROLL_NONE;
}

void SysMenuUpdateMainMenu(void) {}

// For the menus that do not exist yet
void SysMenuOpenNoop(void) {}

void SysMenuUpdateNoop(void) {}

void SysMenuCloseNoop(void) {}

void SysMenuSetPolyBuffer(void* buffer) { g_PolyPtr.poly = buffer; }

void SysMenuDrawTexturedRect(x, y, u, v, w, h, clutY, semiTrans)
s16 x;
s16 y;
u8 u;
u8 v;
s16 w;
s16 h;
s16 clutY;
s16 semiTrans;
{
    setSprt(g_PolyPtr.sprt);
    SetShadeTex(g_PolyPtr.sprt, 1);
    if (semiTrans) {
        SetSemiTrans(g_PolyPtr.sprt, 1);
    }
    setXY0(g_PolyPtr.sprt, x, y);
    setUV0(g_PolyPtr.sprt, u, v);
    setWH(g_PolyPtr.sprt, w, h);
    g_PolyPtr.sprt->clut = GetClut(MENU_CLUT_X, clutY + MENU_CLUT_Y);
    AddPrim(g_CurrentOT, g_PolyPtr.sprt);
    g_PolyPtr.sprt++;
}

// SysMenuDrawTexturedRect with the size on the screen apart from the size in the texture. Unused in the original
void SysMenuDrawScaledRect(x, y, w, h, u, v, tw, th, clut, semiTrans)
s16 x;
s16 y;
s16 w;
s16 h;
u16 u;
u16 v;
u16 tw;
u16 th;
s16 clut;
s16 semiTrans;
{
    SetPolyFT4(g_PolyPtr.ft4);
    SetShadeTex(g_PolyPtr.ft4, 1);
    if (semiTrans) {
        SetSemiTrans(g_PolyPtr.ft4, 1);
    }
    g_PolyPtr.ft4->x0 = x;
    g_PolyPtr.ft4->y0 = y;
    g_PolyPtr.ft4->x1 = x + w;
    g_PolyPtr.ft4->y1 = y;
    g_PolyPtr.ft4->x2 = x;
    g_PolyPtr.ft4->y2 = y + h;
    g_PolyPtr.ft4->x3 = x + w;
    g_PolyPtr.ft4->y3 = y + h;
    g_PolyPtr.ft4->u0 = u;
    g_PolyPtr.ft4->v0 = v;
    g_PolyPtr.ft4->u1 = u + tw;
    g_PolyPtr.ft4->v1 = v;
    g_PolyPtr.ft4->u2 = u;
    g_PolyPtr.ft4->v2 = v + th;
    g_PolyPtr.ft4->u3 = u + tw;
    g_PolyPtr.ft4->v3 = v + th;
    g_PolyPtr.ft4->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y + clut);
    g_PolyPtr.ft4->tpage = MENU_TPAGE(0);
    AddPrim(g_CurrentOT, g_PolyPtr.ft4);
    g_PolyPtr.ft4++;
}

// The portraits are 8bpp
void SysMenuDrawAvatar(x, y, w, h, u, v, tw, th, clut, semiTrans)
s16 x;
s16 y;
s16 w;
s16 h;
u16 u;
u16 v;
u16 tw;
u16 th;
s16 clut;
s16 semiTrans;
{
    SetPolyFT4(g_PolyPtr.ft4);
    SetShadeTex(g_PolyPtr.ft4, 1);
    if (semiTrans) {
        SetSemiTrans(g_PolyPtr.ft4, 1);
    }
    g_PolyPtr.ft4->x0 = x;
    g_PolyPtr.ft4->y0 = y;
    g_PolyPtr.ft4->x1 = x + w;
    g_PolyPtr.ft4->y1 = y;
    g_PolyPtr.ft4->x2 = x;
    g_PolyPtr.ft4->y2 = y + h;
    g_PolyPtr.ft4->x3 = x + w;
    g_PolyPtr.ft4->y3 = y + h;
    g_PolyPtr.ft4->u0 = u;
    g_PolyPtr.ft4->v0 = v;
    g_PolyPtr.ft4->u1 = u + tw;
    g_PolyPtr.ft4->v1 = v;
    g_PolyPtr.ft4->u2 = u;
    g_PolyPtr.ft4->v2 = v + th;
    g_PolyPtr.ft4->u3 = u + tw;
    g_PolyPtr.ft4->v3 = v + th;
    g_PolyPtr.ft4->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y + clut);
    g_PolyPtr.ft4->tpage = GetTPage(1, 0, MENU_TPAGE_X, MENU_TPAGE_Y);
    AddPrim(g_CurrentOT, g_PolyPtr.ft4);
    g_PolyPtr.ft4++;
}

void SysMenuSetDrawArea(RECT* rect) {
    SetDrawArea(g_PolyPtr.dr_area, rect);
    AddPrim(g_CurrentOT, g_PolyPtr.dr_area);
    g_PolyPtr.dr_area++;
}

// Unused in the original
void SysMenuDrawYellowDot(s16 x, s16 y) {
    SetTile1(g_PolyPtr.tile1);
    g_PolyPtr.tile1->x0 = x;
    g_PolyPtr.tile1->y0 = y;
    g_PolyPtr.tile1->r0 = 0xFF;
    g_PolyPtr.tile1->g0 = 0xFF;
    g_PolyPtr.tile1->b0 = 0;
    AddPrim(g_CurrentOT, g_PolyPtr.tile1);
    g_PolyPtr.tile1++;
}

// Unused in the original
void SysMenuDrawLine(s16 x0, s16 y0, s16 x1, s16 y1, s16 isYellow) {
    if (isYellow) {
        SetLineF2(g_PolyPtr.linef2);
        g_PolyPtr.linef2->r0 = 0xFF;
        g_PolyPtr.linef2->g0 = 0xFF;
        g_PolyPtr.linef2->b0 = 0;
    } else {
        SetLineF2(g_PolyPtr.linef2);
        g_PolyPtr.linef2->r0 = 0x80;
        g_PolyPtr.linef2->g0 = 0x80;
        g_PolyPtr.linef2->b0 = 0x80;
    }
    g_PolyPtr.linef2->x0 = x0;
    g_PolyPtr.linef2->y0 = y0;
    g_PolyPtr.linef2->x1 = x1;
    g_PolyPtr.linef2->y1 = y1;
    AddPrim(g_CurrentOT, g_PolyPtr.linef2);
    g_PolyPtr.linef2++;
}

void SysMenuSetTextureWindow(s32 dfe, s32 dtd, s32 tpage, RECT* tw) {
    SetDrawMode(g_PolyPtr.dr_mode, dfe, dtd, tpage, tw);
    AddPrim(g_CurrentOT, g_PolyPtr.dr_mode);
    g_PolyPtr.dr_mode++;
}

void SysMenuSetDrawMode(s32 dfe, s32 dtd, s32 tpage, RECT* tw) {
    SetDrawMode(g_PolyPtr.dr_mode, dfe, dtd, tpage, tw);
    AddPrim(g_CurrentOT, g_PolyPtr.dr_mode);
    g_PolyPtr.dr_mode++;
}

void SysMenuDrawString(x, y, str, color)
s16 x;
s16 y;
u8* str;
u8 color;
{
    RECT rect;
    s16 i;
    u8 u;
    s32 v;
    u8 width;

    for (i = 0; i < g_MenuMaxStringLength; i++) {
        if (*str == TEXT_END) {
            break;
        }
        if (*str == TEXT_NEWLINE) {
            x = DIALOG_TEXT_X;
            y += DIALOG_LINE_HEIGHT;
            str++;
            continue;
        }
        if (*str == TEXT_FONT_PAGE1) {
            str++;
            u = *str % FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
            v = *str / FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE + FONT_PAGE_V;
            setSprt(g_PolyPtr.sprt);
            SetShadeTex(g_PolyPtr.sprt, 1);
            setXY0(g_PolyPtr.sprt, x, y);
            setUV0(g_PolyPtr.sprt, u, v);
            setWH(g_PolyPtr.sprt, FONT_GLYPH_SIZE, FONT_GLYPH_SIZE);
            g_PolyPtr.sprt->clut = GetClut(MENU_CLUT_X, color + FONT_CLUT_Y);
            width = g_FontWidths[*str + FONT_PAGE1_GLYPHS];
        } else {
            u = *str % FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
            v = *str / FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;
            setSprt(g_PolyPtr.sprt);
            SetShadeTex(g_PolyPtr.sprt, 1);
            setXY0(g_PolyPtr.sprt, x, y);
            setUV0(g_PolyPtr.sprt, u, v);
            setWH(g_PolyPtr.sprt, FONT_GLYPH_SIZE, FONT_GLYPH_SIZE);
            g_PolyPtr.sprt->clut = GetClut(MENU_CLUT_X, color + FONT_CLUT_Y);
            if (*str == GLYPH_SPACE) {
                width = g_FontWidths[GLYPH_SPACE_WIDTH];
            } else {
                width = g_FontWidths[*str];
            }
        }
        x += width;
        AddPrim(g_CurrentOT, g_PolyPtr.sprt);
        g_PolyPtr.sprt++;
        str++;
    }
    rect.x = 0;
    rect.y = 0;
    rect.w = 256;
    rect.h = 256;
    SetDrawMode(g_PolyPtr.dr_mode, 0, 1, GetTPage(0, 1, FONT_TPAGE_X, 256), &rect);
    AddPrim(g_CurrentOT, g_PolyPtr.dr_mode);
    g_PolyPtr.dr_mode++;
}

#define DIALOG_GLYPH(firstGlyph, row, clut)                                                                            \
    if (x + g_FontWidths[*str + (firstGlyph)] > maxX) {                                                                \
        x = DIALOG_TEXT_X;                                                                                             \
        y += DIALOG_LINE_HEIGHT;                                                                                       \
    }                                                                                                                  \
    clutX = (clut);                                                                                                    \
    width = g_FontWidths[*str + (firstGlyph)];                                                                         \
    u = *str % FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE;                                                                  \
    v = *str / FONT_GLYPHS_PER_ROW * FONT_GLYPH_SIZE + (row)

// Draws dialog text and returns the y of its last line.
s16 SysMenuDrawDialogString(x, y, maxX, str)
s16 x;
s16 y;
s16 maxX;
u8* str;
{
    RECT rect;
    s16 i;
    s16 ch;
    s16 pos;
    s16 clutX;
    s16 clutY;
    s16 width;
    u8 u;
    s32 v;

    pos = 0;
    for (i = 0; i < 256; i++, pos++) {
        ch = *str;
        if (s_DialogCharsLeft == 0 || *str == TEXT_END) {
            break;
        }
        if (*str == TEXT_NEWLINE) {
            x = DIALOG_TEXT_X;
            y += DIALOG_LINE_HEIGHT;
            str++;
            continue;
        }
        if (*str == TEXT_FONT_PAGE1) {
            str++;
            DIALOG_GLYPH(FONT_PAGE1_GLYPHS, FONT_PAGE_V, MENU_CLUT_X);
        } else if (*str == TEXT_FONT_PAGE2) {
            str++;
            DIALOG_GLYPH(FONT_PAGE2_GLYPHS, 0, MENU_CLUT_X + 16);
        } else if (*str == TEXT_FONT_PAGE3) {
            str++;
            DIALOG_GLYPH(FONT_PAGE3_GLYPHS, FONT_PAGE_V, MENU_CLUT_X + 16);
        } else if (*str == TEXT_FONT_PAGE4) {
            str++;
            DIALOG_GLYPH(FONT_PAGE4_GLYPHS, FONT_PAGE_V, MENU_CLUT_X);
        } else if (*str == TEXT_FONT_PAGE5) {
            str++;
            if (*str < TEXT_ATTR_COLOR) {
                DIALOG_GLYPH(FONT_PAGE5_GLYPHS, FONT_PAGE_V, MENU_CLUT_X + 16);
            } else if (*str < TEXT_ATTR_BLINK) {
                s_DialogColor = *str - TEXT_ATTR_COLOR;
                str++;
                continue;
            } else if (*str == TEXT_ATTR_BLINK) {
                s_DialogBlink ^= 1;
                str++;
                continue;
            } else if (*str == TEXT_ATTR_RAINBOW) {
                s_DialogRainbow ^= 1;
                str++;
                continue;
            }
        } else {
            DIALOG_GLYPH(0, 0, MENU_CLUT_X);
            if (*str == GLYPH_SPACE) {
                width = g_FontWidths[GLYPH_SPACE_WIDTH];
            }
        }
        if (!s_DialogBlink) {
            if (s_DialogRainbow) {
                clutY = (((s_DialogFrame >> 2) + pos) & 7) | FONT_CLUT_Y;
            } else {
                clutY = s_DialogColor + FONT_CLUT_Y;
            }
        } else if (s_DialogRainbow) {
            clutY = (((s_DialogFrame >> 2) + pos) & 7) | FONT_CLUT_Y;
        } else if ((s_DialogFrame >> 2) & 1) {
            clutY = s_DialogColor + FONT_CLUT_Y;
        } else {
            if (s_DialogColor == TEXT_GREY) {
                x += width;
                continue;
            }
            clutY = FONT_CLUT_Y;
        }
        setSprt(g_PolyPtr.sprt);
        SetShadeTex(g_PolyPtr.sprt, 1);
        setXY0(g_PolyPtr.sprt, x, y);
        setUV0(g_PolyPtr.sprt, u, v);
        setWH(g_PolyPtr.sprt, FONT_GLYPH_SIZE, FONT_GLYPH_SIZE);
        g_PolyPtr.sprt->clut = GetClut(clutX, clutY);
        AddPrim(g_CurrentOT, g_PolyPtr.sprt);
        g_PolyPtr.sprt++;
        x += width;
        rect.x = 0;
        rect.y = 0;
        rect.w = 256;
        rect.h = 256;
        s_DialogCharsLeft--;
        switch (ch) {
        case TEXT_FONT_PAGE4:
        case TEXT_FONT_PAGE5:
            SetDrawMode(g_PolyPtr.dr_mode, 0, 1, GetTPage(0, 1, FONT_TPAGE_X + FONT_TPAGE2_DX, 256), &rect);
            break;
        default:
            SetDrawMode(g_PolyPtr.dr_mode, 0, 1, GetTPage(0, 1, FONT_TPAGE_X, 256), &rect);
            break;
        }
        AddPrim(g_CurrentOT, g_PolyPtr.dr_mode);
        g_PolyPtr.dr_mode++;
        str++;
    }
    return y;
}

void SysMenuSetWindowRect(rect, x, y, w, h)
MenuRect* rect;
s16 x;
s16 y;
s16 w;
s16 h;
{
    rect->x = x;
    rect->y = y;
    rect->w = w;
    rect->h = h;
}

// The frame, then the shaded background behind it. A background wider than 224 takes two polygons
void SysMenuDrawWindow(MenuRect* window) {
    RECT rect;
    s32 w;
    s32 h;
    s32 x;
    s32 y;
    s32 step;
    s32 topMid;
    s32 bottomMid;

    if (window->w >= 9) {
        SetPolyFT4(g_PolyPtr.ft4);
        SetShadeTex(g_PolyPtr.ft4, 1);
        setXYWH(g_PolyPtr.ft4, window->x + 4, window->y, window->w - 8, 4);
        setUV4(g_PolyPtr.ft4, 0, 0, window->w - 8, 0, 0, 4, window->w - 8, 4);
        g_PolyPtr.ft4->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y);
        g_PolyPtr.ft4->tpage = GetTPage(0, 0, MENU_TPAGE_X, MENU_TPAGE_Y);
        AddPrim(g_CurrentOT, g_PolyPtr.ft4);
        g_PolyPtr.ft4++;

        rect.x = 0;
        rect.y = 224;
        rect.w = 16;
        rect.h = 16;
        SysMenuSetTextureWindow(0, 1, GetTPage(0, 1, MENU_TPAGE_X, MENU_TPAGE_Y), &rect);

        SetPolyFT4(g_PolyPtr.ft4);
        SetShadeTex(g_PolyPtr.ft4, 1);
        setXYWH(g_PolyPtr.ft4, window->x + 4, window->y + window->h - 4, window->w - 8, 4);
        // original bug: the first w - 16 should be w - 8
        setUV4(g_PolyPtr.ft4, 0, 12, window->w - 16, 12, 0, 16, window->w - 8, 16);
        g_PolyPtr.ft4->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y);
        g_PolyPtr.ft4->tpage = GetTPage(0, 0, MENU_TPAGE_X, MENU_TPAGE_Y);
        AddPrim(g_CurrentOT, g_PolyPtr.ft4);
        g_PolyPtr.ft4++;

        rect.x = 16;
        rect.y = 232;
        rect.w = 16;
        rect.h = 16;
        SysMenuSetTextureWindow(0, 1, GetTPage(0, 1, MENU_TPAGE_X, MENU_TPAGE_Y), &rect);
    }
    if (window->h >= 9) {
        SetPolyFT4(g_PolyPtr.ft4);
        SetShadeTex(g_PolyPtr.ft4, 1);
        setXYWH(g_PolyPtr.ft4, window->x + window->w - 4, window->y + 4, 4, window->h - 8);
        setUV4(g_PolyPtr.ft4, 12, 0, 16, 0, 12, window->h - 8, 16, window->h - 8);
        g_PolyPtr.ft4->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y);
        g_PolyPtr.ft4->tpage = GetTPage(0, 0, MENU_TPAGE_X, MENU_TPAGE_Y);
        AddPrim(g_CurrentOT, g_PolyPtr.ft4);
        g_PolyPtr.ft4++;

        rect.x = 16;
        rect.y = 240;
        rect.w = 16;
        rect.h = 16;
        SysMenuSetTextureWindow(0, 1, GetTPage(0, 1, MENU_TPAGE_X, MENU_TPAGE_Y), &rect);

        SetPolyFT4(g_PolyPtr.ft4);
        SetShadeTex(g_PolyPtr.ft4, 1);
        setXYWH(g_PolyPtr.ft4, window->x, window->y + 4, 4, window->h - 8);
        setUV4(g_PolyPtr.ft4, 0, 0, 4, 0, 0, window->h - 8, 4, window->h - 8);
        g_PolyPtr.ft4->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y);
        g_PolyPtr.ft4->tpage = GetTPage(0, 0, MENU_TPAGE_X, MENU_TPAGE_Y);
        AddPrim(g_CurrentOT, g_PolyPtr.ft4);
        g_PolyPtr.ft4++;

        rect.x = 0;
        rect.y = 240;
        rect.w = 16;
        rect.h = 16;
        SysMenuSetTextureWindow(0, 1, GetTPage(0, 1, MENU_TPAGE_X, MENU_TPAGE_Y), &rect);
    }
    setSprt(g_PolyPtr.sprt);
    SetShadeTex(g_PolyPtr.sprt, 1);
    setXY0(g_PolyPtr.sprt, window->x, window->y);
    setUV0(g_PolyPtr.sprt, 0, 232);
    setWH(g_PolyPtr.sprt, 4, 4);
    g_PolyPtr.sprt->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y);
    AddPrim(g_CurrentOT, g_PolyPtr.sprt);
    g_PolyPtr.sprt++;

    setSprt(g_PolyPtr.sprt);
    SetShadeTex(g_PolyPtr.sprt, 1);
    setXY0(g_PolyPtr.sprt, (window->x + window->w) - 4, window->y);
    setUV0(g_PolyPtr.sprt, 12, 232);
    setWH(g_PolyPtr.sprt, 4, 4);
    g_PolyPtr.sprt->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y);
    AddPrim(g_CurrentOT, g_PolyPtr.sprt);
    g_PolyPtr.sprt++;

    setSprt(g_PolyPtr.sprt);
    SetShadeTex(g_PolyPtr.sprt, 1);
    setXY0(g_PolyPtr.sprt, window->x, (window->y + window->h) - 4);
    setUV0(g_PolyPtr.sprt, 16, 228);
    setWH(g_PolyPtr.sprt, 4, 4);
    g_PolyPtr.sprt->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y);
    AddPrim(g_CurrentOT, g_PolyPtr.sprt);
    g_PolyPtr.sprt++;

    setSprt(g_PolyPtr.sprt);
    SetShadeTex(g_PolyPtr.sprt, 1);
    setXY0(g_PolyPtr.sprt, (window->x + window->w) - 4, (window->y + window->h) - 4);
    setUV0(g_PolyPtr.sprt, 28, 228);
    setWH(g_PolyPtr.sprt, 4, 4);
    g_PolyPtr.sprt->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y);
    AddPrim(g_CurrentOT, g_PolyPtr.sprt);
    g_PolyPtr.sprt++;

    rect.x = 0;
    rect.y = 0;
    rect.w = 256;
    rect.h = 256;
    SysMenuSetTextureWindow(0, 1, GetTPage(0, 1, MENU_TPAGE_X, MENU_TPAGE_Y), &rect);

    if (window->w >= 7 && window->h >= 7) {
        x = window->x + 3;
        y = window->y + 3;
        w = window->w - 6;
        h = window->h - 6;
        if (w <= 224) {
            setPolyGT4(g_PolyPtr.polygt4);
            setXY4(g_PolyPtr.polygt4, x, y, x + w, y, x, y + h, x + w, y + h);
            setUV4(g_PolyPtr.polygt4, 0, 0, w, 0, 0, h, w, h);
            setRGB0(g_PolyPtr.polygt4, 255, 255, 255);
            setRGB1(g_PolyPtr.polygt4, 192, 192, 192);
            setRGB2(g_PolyPtr.polygt4, 128, 128, 128);
            setRGB3(g_PolyPtr.polygt4, 64, 64, 64);
            g_PolyPtr.polygt4->tpage = GetTPage(0, 0, MENU_TPAGE_X, MENU_TPAGE_Y);
            g_PolyPtr.polygt4->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y);
            AddPrim(g_CurrentOT, g_PolyPtr.polygt4);
            g_PolyPtr.polygt4++;
        } else {
            // how much darker the shade is after 224 of w pixels
            step = 64 * 224 / w;
            topMid = 255 - step;
            bottomMid = 128 - step;

            setPolyGT4(g_PolyPtr.polygt4);
            setXY4(g_PolyPtr.polygt4, x, y, x + 224, y, x, y + h, x + 224, y + h);
            setUV4(g_PolyPtr.polygt4, 0, 0, 224, 0, 0, h, 224, h);
            setRGB0(g_PolyPtr.polygt4, 255, 255, 255);
            setRGB1(g_PolyPtr.polygt4, topMid, topMid, topMid);
            setRGB2(g_PolyPtr.polygt4, 128, 128, 128);
            setRGB3(g_PolyPtr.polygt4, bottomMid, bottomMid, bottomMid);
            g_PolyPtr.polygt4->tpage = GetTPage(0, 0, MENU_TPAGE_X, MENU_TPAGE_Y);
            g_PolyPtr.polygt4->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y);
            AddPrim(g_CurrentOT, g_PolyPtr.polygt4);
            g_PolyPtr.polygt4++;

            setPolyGT4(g_PolyPtr.polygt4);
            setXY4(g_PolyPtr.polygt4, x + 224, y, x + w, y, x + 224, y + h, x + w, y + h);
            setUV4(g_PolyPtr.polygt4, 0, 0, w - 224, 0, 0, h, w - 224, h);
            setRGB0(g_PolyPtr.polygt4, topMid, topMid, topMid);
            setRGB1(g_PolyPtr.polygt4, 192, 192, 192);
            setRGB2(g_PolyPtr.polygt4, bottomMid, bottomMid, bottomMid);
            setRGB3(g_PolyPtr.polygt4, 64, 64, 64);
            g_PolyPtr.polygt4->tpage = GetTPage(0, 0, MENU_TPAGE_X, MENU_TPAGE_Y);
            g_PolyPtr.polygt4->clut = GetClut(MENU_CLUT_X, MENU_CLUT_Y);
            AddPrim(g_CurrentOT, g_PolyPtr.polygt4);
            g_PolyPtr.polygt4++;
        }
        rect.x = 96;
        rect.y = 224;
        rect.w = 32;
        rect.h = 32;
        SysMenuSetTextureWindow(0, 1, GetTPage(0, 1, MENU_TPAGE_X, MENU_TPAGE_Y), &rect);
    }
}

// Draws text in 8x8 letters. Kana with a mark are the plain kana plus the mark in the row above.
void SysMenuDraw8widthFont(x, y, str, color)
s16 x;
s16 y;
u8* str;
u8 color;
{
    s16 i;
    s32 v;
    s32 u;
    s32 index;
    u32 c;

    for (i = 0; i < 255; i++) {
        c = *str;
        if (c == TEXT_END) {
            break;
        }
        if (c < CHAR_FIRST_HALF_VOICED) {
            setSprt8(g_PolyPtr.sprt8);
            SetShadeTex(g_PolyPtr.sprt8, 1);
            setXY0(g_PolyPtr.sprt8, x, y - 8);
            setUV0(g_PolyPtr.sprt8, 136, 152);
            g_PolyPtr.sprt8->clut = GetClut(MENU_CLUT_X, color + MENU_CLUT_Y);
            AddPrim(g_CurrentOT, g_PolyPtr.sprt8++);
            index = *str;
            index += 0x40;
            u = ((index & 0xF) * 8) | 0x80;
            index >>= 4;
            index *= 8;
            v = index + 0x80;
        } else if (*str >= 0xB4 && *str < 0xCE) {
            u = ((*str & 0xF) * 8) | 0x80;
            v = ((c >> 4) * 8) | 0x80;
        } else if (*str >= CHAR_FIRST_HALF_VOICED && *str < CHAR_FIRST_UNVOICED) {
            setSprt8(g_PolyPtr.sprt8);
            SetShadeTex(g_PolyPtr.sprt8, 1);
            setXY0(g_PolyPtr.sprt8, x, y - 8);
            setUV0(g_PolyPtr.sprt8, 144, 152);
            g_PolyPtr.sprt8->clut = GetClut(MENU_CLUT_X, color + MENU_CLUT_Y);
            AddPrim(g_CurrentOT, g_PolyPtr.sprt8++);
            index = *str;
            index += 0x17;
            u = ((index & 0xF) * 8) | 0x80;
            index >>= 4;
            index *= 8;
            v = index + 0x80;
        } else {
            u = ((*str & 0xF) * 8) | 0x80;
            v = ((c >> 4) * 8) | 0x80;
        }
        setSprt8(g_PolyPtr.sprt8);
        SetShadeTex(g_PolyPtr.sprt8, 1);
        setXY0(g_PolyPtr.sprt8, x, y);
        setUV0(g_PolyPtr.sprt8, u, v);
        g_PolyPtr.sprt8->clut = GetClut(MENU_CLUT_X, color + MENU_CLUT_Y);
        AddPrim(g_CurrentOT, g_PolyPtr.sprt8++);
        x += 8;
        str++;
    }
}

void SysMenuDrawDigitsWithoutLeadingZeroes(x, y, value, digits, clutY)
s16 x;
s16 y;
s32 value;
s16 digits;
s16 clutY;
{
    s32 div = 1;
    s16 first = 1;
    s16 i;
    s32 digit;
    s32 rest;

    for (i = 1; i < digits; i++) {
        div *= 10;
    }
    rest = value;
    for (i = 1; i < digits; i++) {
        setSprt(g_PolyPtr.sprt);
        SetShadeTex(g_PolyPtr.sprt, 1);
        digit = rest / div;
        setXY0(g_PolyPtr.sprt, x + (i - 1) * 7, y);
        setUV0(g_PolyPtr.sprt, digit * 8 + 136, 0);
        setWH(g_PolyPtr.sprt, 7, 8);
        g_PolyPtr.sprt->clut = GetClut(MENU_CLUT_X, clutY + MENU_CLUT_Y);
        if (first == 0 || digit != 0) {
            first = 0;
            AddPrim(g_CurrentOT, g_PolyPtr.sprt);
            g_PolyPtr.sprt++;
        }
        rest %= div;
        div /= 10;
    }
    setSprt(g_PolyPtr.sprt);
    SetShadeTex(g_PolyPtr.sprt, 1);
    setXY0(g_PolyPtr.sprt, x + (digits - 1) * 7, y);
    setUV0(g_PolyPtr.sprt, rest * 8 + 136, 0);
    setWH(g_PolyPtr.sprt, 7, 8);
    g_PolyPtr.sprt->clut = GetClut(MENU_CLUT_X, clutY + MENU_CLUT_Y);
    AddPrim(g_CurrentOT, g_PolyPtr.sprt);
    g_PolyPtr.sprt++;
}

// Commands in the window at the top right, the window below them still empty
void SysMenuDrawMainMenu(s32 windowId) {
    RECT rect;
    s32 i;

    SysMenuDrawTexturedRect(s_MainMenuCursorX, s_MainMenuCursorY, 224, 8, 24, 16, 1, 1);
    rect.x = 0;
    rect.y = g_MenuRenderBufferIndex == 0 ? 8 : 240;
    rect.w = 384;
    rect.h = 224;
    SysMenuSetDrawArea(&rect);
    rect.x = 0;
    rect.y = 0;
    rect.w = 255;
    rect.h = 255;
    SysMenuSetTextureWindow(0, 1, GetTPage(0, 2, MENU_TPAGE_X, MENU_TPAGE_Y), &rect);
    for (i = 0; i < NUM_MAIN_MENU_ROW; i++) {
        SysMenuDrawString(296, i * 14 + 14, s_MainMenuTexts[i], TEXT_GREY);
    }
    SysMenuSetWindowRect(&s_MainMenuWindow, 288, 8, 72, 151);
    SysMenuDrawWindow(&s_MainMenuWindow);
    SysMenuSetWindowRect(&s_MainMenuWindow, 288, 160, 72, 64);
    SysMenuDrawWindow(&s_MainMenuWindow);
    rect.x = 0;
    rect.y = g_MenuRenderBufferIndex == 0 ? 8 : 240;
    rect.w = 384;
    rect.h = 224;
    SysMenuSetDrawArea(&rect);
}

// Nothing calls this and the next three functions: no menu is ever opened, only the results and the dialogs are drawn
void SysMenuDrawMenus(s32 windowId) {
    s16 i;

    for (i = 0; i < NUM_MENU; i++) {
        if (g_MenuStates[i] == MENU_OPEN) {
            switch (i) {
            case 0:
                SysMenuDrawMainMenu(windowId);
                break;
            }
        }
    }
}

// Original function omits return; non-void return type is required for matching.
s32 SysMenuUpdateMenus(void) {
    s16 i;

    s_MenuCounter = 0;
    for (i = 0; i < NUM_MENU; i++) {
        switch (g_MenuStates[i]) {
        case MENU_CLOSED:
        case MENU_STATE_1:
            break;
        case MENU_OPEN:
            s_MenuUpdateFuncs[i]();
            break;
        case MENU_STATE_3:
        case MENU_STATE_4:
            break;
        }
    }
}

void SysMenuOpenMenu(s32 windowId, s32 mode, s16 menuId) {
    void (*open)() = s_MenuOpenFuncs[menuId];

    g_MenuStates[menuId] = MENU_OPEN;
    open();
}

void SysMenuClearUpdateFunc(s16 menuId) { s_MenuUpdateFuncs[menuId] = NULL; }

// Draws the open field windows: text first, then the frame behind it, each in its own draw environment.
s32 SystemMenuDrawDialog(windows, count, ot, buffer)
WindowData* windows;
s16 count;
OT_TYPE* ot;
s16 buffer;
{
    DRAWENV env;
    MenuRect rect;
    s16 i;
    s32 x;
    s32 y;
    s32 lastLineY;
    s16 left;
    s16 half;
    s32 top;
    s32 clipY;
    s16 halfCurrent;

    s_DialogFrame++;
    SysMenuSetOtag(ot);
    SysMenuSetPoly(g_MenuPolyBuffers[buffer]);
    for (i = 0; i < count; i++) {
        if (windows[i].state) {
            s_DialogColor = TEXT_WHITE;
            s_DialogRainbow = 0;
            s_DialogBlink = 0;
            s_DialogCharsLeft = windows[i].stringLength;
            lastLineY = SysMenuDrawDialogString(DIALOG_TEXT_X, windows[i].textScrollY + 6, windows[i].currentWidth - 3,
                                                windows[i].text);
            if (windows[i].currentHeight - 3 < lastLineY + DIALOG_LINE_HEIGHT) {
                windows[i].isFull = 1;
            } else {
                windows[i].isFull = 0;
            }
            // text is clipped to the part of the window that is open
            x = windows[i].x;
            y = windows[i].y;
            if (buffer != 0) {
                y += 8;
            } else {
                y += 240;
            }
            SetDefDrawEnv(&env, x, y, windows[i].width, windows[i].height);
            env.isbg = 0;
            env.dfe = 1;
            left = windows[i].x;
            half = (windows[i].width >> 1) + 3;
            env.clip.x = left + half - (windows[i].currentWidth >> 1);
            top = windows[i].y;
            half = windows[i].height >> 1;
            halfCurrent = windows[i].currentHeight >> 1;
            if (buffer != 0) {
                clipY = top + (s16)(half + 11) - halfCurrent;
            } else {
                clipY = top + (s16)(half + 243) - halfCurrent;
            }
            env.clip.y = clipY;
            env.clip.w = windows[i].currentWidth - 6;
            env.clip.h = windows[i].currentHeight - 6;
            env.tpage = MENU_TPAGE(2);
            SetDrawEnv(g_PolyPtr.dr_env, &env);
            AddPrim(ot, g_PolyPtr.dr_env);
            g_PolyPtr.dr_env++;
            if (windows[i].width != windows[i].currentWidth || windows[i].height != windows[i].currentHeight) {
                SysMenuSetWindowRect(&rect, (windows[i].width >> 1) - (windows[i].currentWidth >> 1),
                                     (windows[i].height >> 1) - (windows[i].currentHeight >> 1),
                                     windows[i].currentWidth, windows[i].currentHeight);
                SysMenuDrawWindow(&rect);
            } else {
                SysMenuSetWindowRect(&rect, 0, 0, windows[i].width, windows[i].height);
                SysMenuDrawWindow(&rect);
            }
            x = windows[i].x;
            y = windows[i].y;
            if (buffer != 0) {
                y += 8;
            } else {
                y += 240;
            }
            SetDefDrawEnv(&env, x, y, windows[i].width, windows[i].height);
            env.isbg = 0;
            env.dfe = 1;
            env.tpage = MENU_TPAGE(2);
            SetDrawEnv(g_PolyPtr.dr_env, &env);
            AddPrim(ot, g_PolyPtr.dr_env);
            g_PolyPtr.dr_env++;
        }
    }
}

static void PlayMenuSound(u16 soundId) {
    g_AkaoCmd.opcode = AKAO_PLAY_MENU_SOUND;
    g_AkaoCmd.params[0] = soundId;
    g_AkaoCmd.params[1] = soundId;
    AkaoExec();
}

void SysMenuHandleButtons(MenuTable* table) {
    if (table->scrolling == SCROLL_NONE) {
        if ((g_Pad0KeysPressed & PAD_UP) || (g_Pad0KeysRepeat & PAD_UP)) {
            table->row--;
            switch (table->wrapModeY) {
            case WRAP_NONE:
                if (table->row < 0) {
                    table->row = 0;
                    if (table->rowOffset > 0) {
                        table->rowOffset--;
                        table->scrollAnimY = -(SCROLL_FRAMES - 1);
                        table->scrolling = SCROLL_UP;
                        PlayMenuSound(SFX_MENU_CURSOR_MOVE);
                    }
                } else {
                    PlayMenuSound(SFX_MENU_CURSOR_MOVE);
                }
                break;
            case WRAP_SAME:
            case WRAP_NEXT:
                if (table->row < 0) {
                    table->row = table->numRowsPerPage - 1;
                }
                PlayMenuSound(SFX_MENU_CURSOR_MOVE);
                break;
            }
        } else if ((g_Pad0KeysPressed & PAD_DOWN) || (g_Pad0KeysRepeat & PAD_DOWN)) {
            table->row++;
            switch (table->wrapModeY) {
            case WRAP_NONE:
                if (table->row >= table->numRowsPerPage) {
                    table->row = table->numRowsPerPage - 1;
                    if (table->rowOffset < table->numTotalRows - table->numRowsPerPage) {
                        table->scrollAnimY = -1;
                        table->scrolling = SCROLL_DOWN;
                        PlayMenuSound(SFX_MENU_CURSOR_MOVE);
                    }
                } else {
                    PlayMenuSound(SFX_MENU_CURSOR_MOVE);
                }
                break;
            case WRAP_SAME:
            case WRAP_NEXT:
                if (table->row >= table->numRowsPerPage) {
                    table->row = 0;
                }
                PlayMenuSound(SFX_MENU_CURSOR_MOVE);
                break;
            }
        } else if ((g_Pad0KeysPressed & PAD_LEFT) || (g_Pad0KeysRepeat & PAD_LEFT)) {
            switch (table->wrapModeX) {
            case WRAP_NONE:
                table->column--;
                if (table->column < 0) {
                    table->column = 0;
                } else {
                    PlayMenuSound(SFX_MENU_CURSOR_MOVE);
                }
                break;
            case WRAP_SAME:
                table->column--;
                if (table->column < 0) {
                    table->column = table->numColumns - 1;
                }
                PlayMenuSound(SFX_MENU_CURSOR_MOVE);
                break;
            case WRAP_NEXT:
                if (table->column != 0 || table->row != 0 || table->rowOffset != 0) {
                    table->column--;
                    if (table->column < 0) {
                        table->column = table->numColumns - 1;
                        table->row--;
                        if (table->row < 0) {
                            table->row = 0;
                            if (table->rowOffset > 0) {
                                table->rowOffset--;
                                table->scrollAnimY = -(SCROLL_FRAMES - 1);
                                table->scrolling = SCROLL_UP;
                            }
                        }
                    }
                    PlayMenuSound(SFX_MENU_CURSOR_MOVE);
                }
                break;
            }
        } else if ((g_Pad0KeysPressed & PAD_RIGHT) || (g_Pad0KeysRepeat & PAD_RIGHT)) {
            switch (table->wrapModeX) {
            case WRAP_NONE:
                table->column++;
                if (table->column >= table->numColumns) {
                    table->column = table->numColumns - 1;
                } else {
                    PlayMenuSound(SFX_MENU_CURSOR_MOVE);
                }
                break;
            case WRAP_SAME:
                table->column++;
                if (table->column >= table->numColumns) {
                    table->column = 0;
                }
                PlayMenuSound(SFX_MENU_CURSOR_MOVE);
                break;
            case WRAP_NEXT:
                if (table->column != table->numColumns - 1 || table->row != table->numRowsPerPage - 1 ||
                    table->rowOffset != table->numTotalRows - table->numRowsPerPage) {
                    table->column++;
                    if (table->column >= table->numColumns) {
                        table->column = 0;
                        if (table->row >= table->numColumns) {
                            table->column = 0;
                        }
                        table->row++;
                        if (table->row >= table->numRowsPerPage) {
                            table->row = table->numRowsPerPage - 1;
                            if (table->rowOffset < table->numTotalRows - table->numRowsPerPage) {
                                table->scrollAnimY = -1;
                                table->scrolling = SCROLL_DOWN;
                            }
                        }
                    }
                    PlayMenuSound(SFX_MENU_CURSOR_MOVE);
                }
                break;
            }
        } else if ((g_Pad0KeysPressed & PAD_R1) || (g_Pad0KeysRepeat & PAD_R1)) {
            table->rowOffset += table->numRowsPerPage;
            if (table->rowOffset > table->numTotalRows - table->numRowsPerPage) {
                table->rowOffset = table->numTotalRows - table->numRowsPerPage;
            } else {
                PlayMenuSound(SFX_MENU_CURSOR_MOVE);
            }
        } else if ((g_Pad0KeysPressed & PAD_L1) || (g_Pad0KeysRepeat & PAD_L1)) {
            table->rowOffset -= table->numRowsPerPage;
            if (table->rowOffset < 0) {
                table->rowOffset = 0;
            } else {
                PlayMenuSound(SFX_MENU_CURSOR_MOVE);
            }
        }
    } else {
        switch (table->scrolling) {
        case SCROLL_UP:
            table->scrollAnimY++;
            if (table->scrollAnimY == 0) {
                table->scrolling = SCROLL_NONE;
                table->scrollAnimY = 0;
            }
            break;
        case SCROLL_DOWN:
            table->scrollAnimY--;
            if (table->scrollAnimY == -SCROLL_FRAMES) {
                table->scrolling = SCROLL_NONE;
                table->scrollAnimY = 0;
                table->rowOffset++;
            }
            break;
        }
    }
}
