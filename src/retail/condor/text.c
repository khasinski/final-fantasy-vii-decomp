//! PSYQ=3.3
#include "condor.h"

#define CONDOR_POPUP_PANELS 59
#define CONDOR_POPUP_HEAL 0x8000 // in the timer, for a number that was added

// The numbers that float up from a unit after a hit.
void CondorUpdatePopups(void) {
    s32 i;
    s16 timer;

    for (i = 0; i < CONDOR_POPUPS; i++) {
        if (g_CondorPopups[i].timer != 0) {
            g_CondorPopups[i].timer++;
            timer = g_CondorPopups[i].timer & 0x7FFF;
            if (timer == 2) {
                if (!(g_CondorPopups[i].timer & CONDOR_POPUP_HEAL)) {
                    CondorSetPanelClut(i + CONDOR_POPUP_PANELS, 0);
                } else {
                    CondorSetPanelClut(i + CONDOR_POPUP_PANELS, 4);
                }
            }
            if (timer >= 36) {
                g_CondorPopups[i].timer = 0;
            } else {
                g_CondorPanels[i + CONDOR_POPUP_PANELS].x = g_CondorPopups[i].x;
                g_CondorPanels[i + CONDOR_POPUP_PANELS].y = g_CondorPopups[i].y - (timer >> 1);
                CondorDrawPanel(i + CONDOR_POPUP_PANELS, CONDOR_STAY, 0);
            }
        }
    }
}

// Puts the two digits of a number that floats up from a unit into the picture that is uploaded next.
void CondorInitPopupDigits(s32 slot, s32 value) {
    u32* dst;
    s32 digit;
    s32 i;

    dst = &((u32*)g_CondorPopupImage)[slot * 2];
    digit = value % 100 / 10;
    if (digit != 0 || value >= 100) {
        for (i = 0; i < 8; i++) {
            *dst = CONDOR_DIGITS[i][digit];
            dst += 32;
        }
    } else {
        for (i = 0; i < 8; i++) {
            *dst = 0;
            dst += 32;
        }
    }
    dst = &((u32*)g_CondorPopupImage)[slot * 2];
    digit = value % 10;
    for (i = 0; i < 8; i++) {
        dst[1] = CONDOR_DIGITS[i][digit];
        dst += 32;
    }
    g_CondorUploadPopups++;
}

static inline void CondorCopyDigit(u8 digit, u8 column) {
    s32 row;

    if (digit != 0xFF) {
        for (row = 0; row < 8; row++) {
            g_CondorImage[column + row * 2] = CONDOR_DIGITS[row][digit];
        }
    }
}

// Uploads the numbers of soldiers and of enemies.
void CondorUpdateUnitCounts(void) {
    u8 digits[2];
    s32 i;

    for (i = 0; i < 16; i++) {
        g_CondorImage[i] = 0;
    }
    g_CondorDigitCount = 0;
    g_CondorNumber = g_CondorAllyCount;
    digits[0] = CondorNextDigit(10);
    digits[1] = CondorNextDigit(1);
    CondorCopyDigit(digits[0], 0);
    CondorCopyDigit(digits[1], 1);
    g_CondorUploadRect.x = 0x3C8;
    g_CondorUploadRect.y = 16;
    g_CondorUploadRect.w = 4;
    g_CondorUploadRect.h = 8;
    LoadImage(&g_CondorUploadRect, g_CondorImage);
    DrawSync(0);

    for (i = 0; i < 32; i++) {
        g_CondorImage[i] = 0;
    }
    g_CondorDigitCount = 0;
    g_CondorNumber = g_CondorEnemyCount;
    digits[0] = CondorNextDigit(10);
    digits[1] = CondorNextDigit(1);
    CondorCopyDigit(digits[0], 0);
    CondorCopyDigit(digits[1], 1);
    g_CondorUploadRect.x = 0x3C8;
    g_CondorUploadRect.y = 40;
    g_CondorUploadRect.w = 4;
    g_CondorUploadRect.h = 8;
    LoadImage(&g_CondorUploadRect, g_CondorImage);
    DrawSync(0);
}

static inline void CondorUploadImage(RECT* rect, u32* image, s16 x, s16 y, s16 w, s16 h) {
    rect->x = x;
    rect->y = y;
    rect->w = w;
    rect->h = h;
    LoadImage(rect, image);
}

// The name of a kind of soldier and the number of this one.
void CondorUploadName(s16 type, s16 index) {
    u8 digits[2];
    s32 i;
    s32 j;
    s32 out;
    s32 src;

    out = 0;
#ifdef CONDOR_WIDE_TEXT
    // The word for no unit is there all the time.
    if (type != -1) {
#else
    if (type == -1) {
        src = CONDOR_NO_NAME;
        for (i = 0; i < 16; i++) {
            for (j = 0; j < 11; j++) {
                g_CondorImage[out++] = *(u32*)(src * 2048 + i * 128 + j * 4 + (s32)CONDOR_TEXTS);
            }
        }
        CondorUploadImage(&g_CondorNameRect, g_CondorImage, 0x3AA, 3, 22, 16);
        DrawSync(0);
    } else {
#endif
        if (index == -1) {
            digits[0] = 11;
            digits[1] = 11;
        } else {
            g_CondorNumber = g_CondorUnits[index].serial;
            if (g_CondorSubMode == CONDOR_MODE_RING) {
                g_CondorNumber = g_CondorUnitSerials[type];
            }
            g_CondorDigitCount = 0;
            digits[0] = CondorNextDigit(10);
            digits[1] = CondorNextDigit(1);
            if (digits[0] == 0xFF) {
                digits[0] = 0;
            }
        }
        // Six names below each other, and then the next column.
        i = type / 6;
        src = i * 8 + type % 6 * 512;
        for (i = 0; i < 16; i++) {
            for (j = 0; j < 8; j++) {
                g_CondorImage[out++] = *(u32*)(src * 4 + i * 128 + j * 4 + (s32)CONDOR_NAMES);
            }
            g_CondorImage[out++] = *(u32*)((s32)CONDOR_BIG_DIGITS + digits[0] * 4 + i * 128);
            g_CondorImage[out++] = *(u32*)((s32)CONDOR_BIG_DIGITS + digits[1] * 4 + i * 128);
            g_CondorImage[out++] = 0;
        }
        CondorUploadImage(&g_CondorNameRect, g_CondorImage, 0x3AA, 3, 22, 16);
        DrawSync(0);
    }
}

// Takes the next digit off the number. The result is 0xFF for a place that stays empty.
inline u8 CondorNextDigit(u32 unit) {
    u32 number;
    u32 digit;

    number = g_CondorNumber;
    if (number == 0) {
        if (g_CondorDigitCount == 0) {
            if (unit != 1) {
                return 0xFF;
            }
            return 0;
        }
        return 0;
    }
    digit = number / unit;
    if (digit == 0) {
        if (g_CondorDigitCount == 0) {
            return 0xFF;
        }
        return 0;
    }
    g_CondorDigitCount++;
    g_CondorNumber = number - digit * unit;
    return digit;
}

static inline void CondorCopyPointDigit(u8 digit, u8 column) {
    s32 row;

    if (digit != 0xFF) {
        for (row = 0; row < 8; row++) {
            g_CondorImage[column + row * 16] = CONDOR_DIGITS[row][digit];
        }
    }
}

// Uploads the points of the chosen unit, like 120/200, and its name.
void CondorDrawUnitHpText(void) {
    u8 digits[10];
    s32 i;

    digits[0] = 0xFF;
    digits[1] = 0xFF;
    digits[2] = 0xFF;
    g_CondorDigitCount = 0;
    g_CondorNumber = g_CondorUnits[g_CondorCurUnit].hp;
    digits[3] = CondorNextDigit(100);
    digits[4] = CondorNextDigit(10);
    digits[5] = CondorNextDigit(1);
    digits[6] = 12;
    g_CondorDigitCount = 0;
    g_CondorNumber = g_CondorUnits[g_CondorCurUnit].maxHp;
    digits[7] = CondorNextDigit(100);
    digits[8] = CondorNextDigit(10);
    digits[9] = CondorNextDigit(1);
    for (i = 0; i < 0x200; i++) {
        g_CondorImage[i] = 0;
    }
    for (i = 0; i < 10; i++) {
        CondorCopyPointDigit(digits[i], i);
    }
    g_CondorUploadRect.x = 0x3C0;
    g_CondorUploadRect.y = 0xD0;
    g_CondorUploadRect.w = 0x20;
    g_CondorUploadRect.h = 0x10;
    LoadImage(&g_CondorUploadRect, g_CondorImage);
    DrawSync(0);
    CondorUploadName(g_CondorUnits[g_CondorCurUnit].type, g_CondorCurUnit);
}

// Where a glyph is in the picture. The word after a sum of money, from 0x80 on, has a place of its own.
static inline s32 CondorFindGlyph(u8 glyph, s32 wordPlace) {
    s32 place;

    place = glyph;
    if (place >= 0x80) {
        place = (place & 0x7F) + wordPlace;
    }
    return place;
}

static inline void CondorCopyFundsGlyph(u8 glyph, u8 column, u8 width) {
    s32 row;
    s32 src;

    if (glyph != 0xFF) {
        src = CondorFindGlyph(glyph, 0x100);
        for (row = 0; row < 8; row++) {
            g_CondorFundsImage[column + row * width] = CONDOR_DIGITS[row][src];
        }
    }
}

// The word after a sum of money.
#ifdef CONDOR_WIDE_TEXT
#define CONDOR_GIL_GLYPHS 3
#else
#define CONDOR_GIL_GLYPHS 2
#endif

// Uploads the money that is left and, below it, what the chosen kind of unit costs.
void CondorDrawFunds(CondorUnitKind* kind) {
    u8 glyphs[7 + CONDOR_GIL_GLYPHS];
    s32 i;

    for (i = 0; i < 0x200; i++) {
        g_CondorFundsImage[i] = 0;
    }
    g_CondorDigitCount = 0;
    g_CondorNumber = g_CondorFunds;
    glyphs[0] = CondorNextDigit(1000000);
    glyphs[1] = CondorNextDigit(100000);
    glyphs[2] = CondorNextDigit(10000);
    glyphs[3] = CondorNextDigit(1000);
    glyphs[4] = CondorNextDigit(100);
    glyphs[5] = CondorNextDigit(10);
    glyphs[6] = CondorNextDigit(1);
    glyphs[7] = 0x8B;
    glyphs[8] = 0x8C;
#ifdef CONDOR_WIDE_TEXT
    glyphs[9] = 0x8D;
#endif
    for (i = 0; i < 7 + CONDOR_GIL_GLYPHS; i++) {
        CondorCopyFundsGlyph(glyphs[i], i + 10, 10);
    }
    g_CondorDigitCount = 0;
    g_CondorUnitCost = kind->cost;
    g_CondorNumber = kind->cost;
    glyphs[0] = CondorNextDigit(1000);
    glyphs[1] = CondorNextDigit(100);
    glyphs[2] = CondorNextDigit(10);
    glyphs[3] = CondorNextDigit(1);
    glyphs[4] = 0x8B;
    glyphs[5] = 0x8C;
#ifdef CONDOR_WIDE_TEXT
    glyphs[6] = 0x8D;
#endif
    for (i = 0; i < 4 + CONDOR_GIL_GLYPHS; i++) {
        CondorCopyFundsGlyph(glyphs[i], i + 123, 10);
    }
    g_CondorUploadRect.x = 0x3E0;
    g_CondorUploadRect.y = 0xC0;
    g_CondorUploadRect.w = 20;
    g_CondorUploadRect.h = 32;
    LoadImage(&g_CondorUploadRect, g_CondorFundsImage);
    DrawSync(0);
}

static inline void CondorCopyInfoGlyph(u8 glyph, u8 column, u8 width) {
    s32 row;
    s32 src;

    if (glyph != 0xFF) {
        src = CondorFindGlyph(glyph, 0x80);
        for (row = 0; row < 8; row++) {
            g_CondorImage[column + row * width] = CONDOR_DIGITS[row][src];
        }
    }
}

// Uploads the portrait, the points, the attack and the range of the kind of unit in the menu.
void CondorDrawKindInfo(s16 type) {
    u8 glyphs[16];
    u8 portraits[] = {10, 6, 0, 0, 0, 2, 0, 4, 0, 6, 5, 0, 5, 2, 5, 4, 5, 6, 10, 6, 10, 6, 10, 6, 10, 0, 10, 2};
    CondorUnitKind* kind;
    s32 i;

    CondorUploadImage(&g_CondorPortraitRect,
                      (u32*)CONDOR_PORTRAITS + (u16)(portraits[type * 2] * 2 | portraits[type * 2 + 1] << 9), 0x3C0,
                      0xC0, 64, 32);
    DrawSync(0);
    for (i = 0; i < 0x200; i++) {
        g_CondorImage[i] = 0;
    }
    kind = CONDOR_KINDS;
    kind += type;

    g_CondorNumber = kind->hp;
    g_CondorDigitCount = 0;
    glyphs[0] = CondorNextDigit(100);
    glyphs[1] = CondorNextDigit(10);
    glyphs[2] = CondorNextDigit(1);
    for (i = 0; i < 3; i++) {
        CondorCopyInfoGlyph(glyphs[i], i, 6);
    }

    g_CondorHpTextX = 0;
    g_CondorNumber = kind->attack;
    if (g_CondorNumber == 0) {
        glyphs[0] = 0xFF;
        glyphs[1] = 14;
        for (i = 0; i < 2; i++) {
            CondorCopyInfoGlyph(glyphs[i], i + 96, 6);
        }
        g_CondorAttackTextX = 0;
    } else {
        g_CondorDigitCount = 0;
        glyphs[0] = CondorNextDigit(100);
        glyphs[1] = CondorNextDigit(10);
        glyphs[2] = CondorNextDigit(1);
        for (i = 0; i < 3; i++) {
            CondorCopyInfoGlyph(glyphs[i], i + 96, 6);
        }
        g_CondorAttackTextX = 8;
        if (glyphs[1] != 0xFF) {
            g_CondorAttackTextX = 4;
        }
        if (glyphs[0] != 0xFF) {
            g_CondorAttackTextX = 0;
        }
    }

    g_CondorNumber = kind->range;
    if (g_CondorNumber < 2) {
        glyphs[0] = 0xFF;
        glyphs[1] = 0xFF;
        if (g_CondorNumber == 0) {
            glyphs[2] = 14;
        } else {
            glyphs[2] = 1;
        }
        for (i = 0; i < 3; i++) {
            CondorCopyInfoGlyph(glyphs[i], i + 192, 6);
        }
    } else {
        glyphs[0] = 1;
        glyphs[1] = 13;
        glyphs[2] = g_CondorNumber;
        for (i = 0; i < 3; i++) {
            CondorCopyInfoGlyph(glyphs[i], i + 192, 6);
        }
    }
    g_CondorUploadRect.x = 0x3D8;
    g_CondorUploadRect.y = 0xC0;
    g_CondorUploadRect.w = 12;
    g_CondorUploadRect.h = 48;
    LoadImage(&g_CondorUploadRect, g_CondorImage);
    DrawSync(0);
    CondorDrawFunds(kind);
}
