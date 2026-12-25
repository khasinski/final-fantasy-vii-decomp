#ifndef MAIN_SYSMENU_H
#define MAIN_SYSMENU_H

#include <game.h>

// Control codes of the FF7 text encoding. Plain characters are glyph indices.
enum {
    TEXT_NEWLINE = 0xE7,
    TEXT_FONT_PAGE1 = 0xFA,
    TEXT_FONT_PAGE2 = 0xFB,
    TEXT_FONT_PAGE3 = 0xFC,
    TEXT_FONT_PAGE4 = 0xFD,
    TEXT_FONT_PAGE5 = 0xFE, // or a dialog attribute when the next byte is 0xD2 and up
    TEXT_END = 0xFF,
};

// Second byte of a 0xFE dialog attribute.
enum {
    TEXT_ATTR_COLOR = 0xD2, // 0xD2-0xD9: one of 8 colours
    TEXT_ATTR_BLINK = 0xDA,
    TEXT_ATTR_RAINBOW = 0xDB,
};

// First glyph of each font page in g_FontWidths.
#define FONT_PAGE1_GLYPHS 231
#define FONT_PAGE2_GLYPHS 441
#define FONT_PAGE3_GLYPHS 672
#define FONT_PAGE4_GLYPHS 882
#define FONT_PAGE5_GLYPHS 1092

#define GLYPH_SPACE 0x3F
#define GLYPH_SPACE_WIDTH 0xB0 // the space is as wide as this glyph

#define FONT_GLYPH_SIZE 12
#define FONT_GLYPHS_PER_ROW 21
#define FONT_PAGE_V 132 // lower half of a texture page: font pages 1, 3, 4 and 5 start here
#define FONT_TPAGE_X 896
#define FONT_TPAGE2_DX (-64)                        // pages 4 and 5 live in the texture page to the left
#define FONT_CLUT_Y 496                             // 8 text colours, one per row
#define FONT_TPAGE(x) ((((x) & 0x3FF) >> 6) | 0x30) // 4bpp, additive, y 256

// Colours of text and digits: rows from FONT_CLUT_Y and MENU_CLUT_Y
typedef enum {
    TEXT_GREY = 0,
    TEXT_RED = 2,
    TEXT_YELLOW = 6,
    TEXT_WHITE = 7,
} MenuTextColor;

// Window frame, cursor, digit and portrait texture page and its CLUTs.
#define MENU_TPAGE_X 960
#define MENU_TPAGE_Y 256
#define MENU_TPAGE(abr) (0x1F | ((abr) << 5)) // the same, 4bpp, with a semi-transparency rate
#define MENU_CLUT_X 256
#define MENU_CLUT_Y 480

#define CHAR_FIRST_HALF_VOICED 0x29 // kana with a voicing mark come first, then those with the round mark
#define CHAR_FIRST_UNVOICED 0x33

#define LEVEL_BAR_WIDTH 61 // full bar of the way to the next level

extern Gpu g_PolyPtr; // next free primitive

void SysMenuLoadTim(u_long* addr);
void SysMenuInit(void);
void SysMenuSetPoly(void* prim);
void SysMenuSetOtag(OT_TYPE* ot);
void SysMenuInitMainMenu(void);
void SysMenuUpdateMainMenu(void);
void SysMenuOpenNoop(void);
void SysMenuUpdateNoop(void);
void SysMenuCloseNoop(void);
void SysMenuSetPolyBuffer(void* buffer);
void SysMenuDrawTexturedRect(s32 x, s32 y, s32 u, s32 v, s32 w, s32 h, s32 clutY, s32 semiTrans);
void SysMenuDrawScaledRect(s32 x, s32 y, s32 w, s32 h, s32 u, s32 v, s32 tw, s32 th, s32 clut, s32 semiTrans);
void SysMenuDrawAvatar(s32 x, s32 y, s32 w, s32 h, s32 u, s32 v, s32 tw, s32 th, s32 clut, s32 semiTrans);
void SysMenuSetDrawArea(RECT* rect);
void SysMenuDrawYellowDot(s16 x, s16 y);
void SysMenuDrawLine(s16 x0, s16 y0, s16 x1, s16 y1, s16 isYellow);
void SysMenuSetTextureWindow(s32 dfe, s32 dtd, s32 tpage, RECT* tw);
void SysMenuSetDrawMode(s32 dfe, s32 dtd, s32 tpage, RECT* tw);
void SysMenuDrawString(s32 x, s32 y, u8* str, s32 color);
s16 SysMenuDrawDialogString(s32 x, s32 y, s32 maxX, u8* str);
void SysMenuSetWindowRect(MenuRect* rect, s32 x, s32 y, s32 w, s32 h);
void SysMenuDrawWindow(MenuRect* window);
void SysMenuDraw8widthFont(s32 x, s32 y, u8* str, s32 color);
void SysMenuDrawDigitsWithoutLeadingZeroes(s32 x, s32 y, s32 value, s32 digits, s32 clutY);
void SysMenuDrawMainMenu(s32 windowId);
void SysMenuDrawMenus(s32 windowId);
s32 SysMenuUpdateMenus(void);
void SysMenuOpenMenu(s32 windowId, s32 mode, s16 menuId);
void SysMenuClearUpdateFunc(s16 menuId);
s32 SystemMenuDrawDialog(WindowData* windows, s32 count, OT_TYPE* ot, s32 buffer);
void SysMenuHandleButtons(MenuTable* table);

extern u8 g_MenuPolyBuffers[2][0x2000];

#endif
