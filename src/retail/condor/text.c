//! PSYQ=3.3
#include "condor.h"

// Glyphs of the small digits, which come after the ten of them.
#define CONDOR_GLYPH_SLASH 12
#define CONDOR_GLYPH_TO 13
#define CONDOR_GLYPH_NONE 14 // for a kind that does not attack
#define CONDOR_GLYPH_WORD 0x80
#define CONDOR_GLYPH_EMPTY 0xFF

// The numbers that float up from a unit that was hurt or healed.
void CondorUpdatePopups(void) {
    s32 i;
    s16 timer;

    for (i = 0; i < CONDOR_POPUPS; i++) {
        if (g_CondorPopups[i].timer != 0) {
            g_CondorPopups[i].timer++;
            timer = g_CondorPopups[i].timer & 0xFFFF & ~CONDOR_POPUP_HEAL;
            if (timer == 2) {
                if (!(g_CondorPopups[i].timer & CONDOR_POPUP_HEAL)) {
                    CondorSetPanelClut(i + CONDOR_PANEL_POPUPS, 0);
                } else {
                    CondorSetPanelClut(i + CONDOR_PANEL_POPUPS, 4);
                }
            }
            if (timer >= 36) {
                g_CondorPopups[i].timer = 0;
            } else {
                g_CondorPanels[i + CONDOR_PANEL_POPUPS].x = g_CondorPopups[i].x;
                g_CondorPanels[i + CONDOR_PANEL_POPUPS].y = g_CondorPopups[i].y - (timer >> 1);
                CondorDrawPanel(i + CONDOR_PANEL_POPUPS, CONDOR_STAY, 0);
            }
        }
    }
}

// Puts the two digits of a number that floats up from a unit into the picture that is uploaded next.
void CondorInitPopupDigits(s32 slot, s32 value) {
    u32* dst;
    s32 digit;
    s32 i;

    dst = &g_CondorPopupImage[0][slot * 2];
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
    dst = &g_CondorPopupImage[0][slot * 2];
    digit = value % 10;
    for (i = 0; i < 8; i++) {
        dst[1] = CONDOR_DIGITS[i][digit];
        dst += 32;
    }
    g_CondorUploadPopups++;
}

static inline void CondorCopyDigit(u8 digit, u8 column) {
    s32 row;

    if (digit != CONDOR_GLYPH_EMPTY) {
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
    setRECT(&g_CondorUploadRect, CONDOR_PANELS_VRAM_X + 8, 16, 4, 8);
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
    setRECT(&g_CondorUploadRect, CONDOR_PANELS_VRAM_X + 8, 40, 4, 8);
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
    // The "Yes / No" confirmation prompt is pre-uploaded by CondorUploadYesNo.
    if (type != -1) {
#else
    if (type == -1) {
        src = CONDOR_TEXT_YES_NO;
        for (i = 0; i < 16; i++) {
            for (j = 0; j < 11; j++) {
                g_CondorImage[out++] = CONDOR_TEXTS[src][i][j];
            }
        }
        CondorUploadImage(&g_CondorNameRect, g_CondorImage, CONDOR_FRAMES_VRAM_X + 0x2A, 3, 22, 16);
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
            if (digits[0] == CONDOR_GLYPH_EMPTY) {
                digits[0] = 0;
            }
        }
        // Six names below each other, and then the next column. With two indexes the copies below give other code.
        i = type / 6;
        src = i * 8 + type % 6 * 512;
        for (i = 0; i < 16; i++) {
            for (j = 0; j < 8; j++) {
                g_CondorImage[out++] = *(CONDOR_NAMES[i] + src + j);
            }
            g_CondorImage[out++] = *(CONDOR_BIG_DIGITS[0] + digits[0] + i * 32);
            g_CondorImage[out++] = *(CONDOR_BIG_DIGITS[0] + digits[1] + i * 32);
            g_CondorImage[out++] = 0;
        }
        CondorUploadImage(&g_CondorNameRect, g_CondorImage, CONDOR_FRAMES_VRAM_X + 0x2A, 3, 22, 16);
        DrawSync(0);
    }
}

// Takes the next digit off the number. The result is CONDOR_GLYPH_EMPTY for a place that stays empty.
inline u8 CondorNextDigit(u32 unit) {
    u32 number;
    u32 digit;

    number = g_CondorNumber;
    if (number == 0) {
        if (g_CondorDigitCount == 0) {
            if (unit != 1) {
                return CONDOR_GLYPH_EMPTY;
            }
            return 0;
        }
        return 0;
    }
    digit = number / unit;
    if (digit == 0) {
        if (g_CondorDigitCount == 0) {
            return CONDOR_GLYPH_EMPTY;
        }
        return 0;
    }
    g_CondorDigitCount++;
    g_CondorNumber = number - digit * unit;
    return digit;
}

static inline void CondorCopyPointDigit(u8 digit, u8 column) {
    s32 row;

    if (digit != CONDOR_GLYPH_EMPTY) {
        for (row = 0; row < 8; row++) {
            g_CondorImage[column + row * 16] = CONDOR_DIGITS[row][digit];
        }
    }
}

// Uploads the points of the chosen unit, like 120/200, and its name.
void CondorDrawUnitHpText(void) {
    u8 digits[10];
    s32 i;

    digits[0] = CONDOR_GLYPH_EMPTY;
    digits[1] = CONDOR_GLYPH_EMPTY;
    digits[2] = CONDOR_GLYPH_EMPTY;
    g_CondorDigitCount = 0;
    g_CondorNumber = g_CondorUnits[g_CondorCurUnit].hp;
    digits[3] = CondorNextDigit(100);
    digits[4] = CondorNextDigit(10);
    digits[5] = CondorNextDigit(1);
    digits[6] = CONDOR_GLYPH_SLASH;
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
    setRECT(&g_CondorUploadRect, CONDOR_PANELS_VRAM_X, 0xD0, 0x20, 0x10);
    LoadImage(&g_CondorUploadRect, g_CondorImage);
    DrawSync(0);
    CondorUploadName(g_CondorUnits[g_CondorCurUnit].type, g_CondorCurUnit);
}

// Where a glyph is in the picture. The pieces of the word after a sum of money, from CONDOR_GLYPH_WORD on, have a
// place of their own.
static inline s32 CondorFindGlyph(u8 glyph, s32 wordPlace) {
    s32 place;

    place = glyph;
    if (place >= CONDOR_GLYPH_WORD) {
        place = (place & 0x7F) + wordPlace;
    }
    return place;
}

static inline void CondorCopyFundsGlyph(u8 glyph, u8 column, u8 width) {
    s32 row;
    s32 src;

    if (glyph != CONDOR_GLYPH_EMPTY) {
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
    glyphs[7] = CONDOR_GLYPH_WORD + 11;
    glyphs[8] = CONDOR_GLYPH_WORD + 12;
#ifdef CONDOR_WIDE_TEXT
    glyphs[9] = CONDOR_GLYPH_WORD + 13;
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
    glyphs[4] = CONDOR_GLYPH_WORD + 11;
    glyphs[5] = CONDOR_GLYPH_WORD + 12;
#ifdef CONDOR_WIDE_TEXT
    glyphs[6] = CONDOR_GLYPH_WORD + 13;
#endif
    for (i = 0; i < 4 + CONDOR_GIL_GLYPHS; i++) {
        CondorCopyFundsGlyph(glyphs[i], i + 123, 10);
    }
    setRECT(&g_CondorUploadRect, CONDOR_PANELS_VRAM_X + 0x20, 0xC0, 20, 32);
    LoadImage(&g_CondorUploadRect, g_CondorFundsImage);
    DrawSync(0);
}

static inline void CondorCopyInfoGlyph(u8 glyph, u8 column, u8 width) {
    s32 row;
    s32 src;

    if (glyph != CONDOR_GLYPH_EMPTY) {
        src = CondorFindGlyph(glyph, 0x80);
        for (row = 0; row < 8; row++) {
            g_CondorImage[column + row * width] = CONDOR_DIGITS[row][src];
        }
    }
}

// Uploads the portrait, the points, the attack and the range of the kind of unit in the menu.
void CondorDrawKindInfo(s16 type) {
    u8 glyphs[16];
    // Where the portrait of each kind is in the picture: column and row, both in units of 16 pixels
    u8 portraits[] = {
        10, 6, // none
        0, 0,  // CONDOR_FIGHTER
        0, 2,  // CONDOR_ATTACKER
        0, 4,  // CONDOR_DEFENDER
        0, 6,  // CONDOR_SHOOTER
        5, 0,  // CONDOR_STONER
        5, 2,  // CONDOR_TRISTONER
        5, 4,  // CONDOR_CATAPULT
        5, 6,  // CONDOR_FIRE_CATAPULT
        10, 6, // none
        10, 6, // none
        10, 6, // CONDOR_BOMB has none
        10, 0, // CONDOR_REPAIRER
        10, 2, // CONDOR_WORKER
    };
    CondorUnitKind* kind;
    s32 i;

    CondorUploadImage(&g_CondorUnitDescRect,
                      (u32*)CONDOR_UNIT_DESCS + (u16)(portraits[type * 2] * 2 | portraits[type * 2 + 1] << 9),
                      CONDOR_PANELS_VRAM_X, 0xC0, 64, 32);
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
        glyphs[0] = CONDOR_GLYPH_EMPTY;
        glyphs[1] = CONDOR_GLYPH_NONE;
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
        if (glyphs[1] != CONDOR_GLYPH_EMPTY) {
            g_CondorAttackTextX = 4;
        }
        if (glyphs[0] != CONDOR_GLYPH_EMPTY) {
            g_CondorAttackTextX = 0;
        }
    }

    g_CondorNumber = kind->range;
    if (g_CondorNumber < 2) {
        glyphs[0] = CONDOR_GLYPH_EMPTY;
        glyphs[1] = CONDOR_GLYPH_EMPTY;
        if (g_CondorNumber == 0) {
            glyphs[2] = CONDOR_GLYPH_NONE;
        } else {
            glyphs[2] = 1;
        }
        for (i = 0; i < 3; i++) {
            CondorCopyInfoGlyph(glyphs[i], i + 192, 6);
        }
    } else {
        glyphs[0] = 1;
        glyphs[1] = CONDOR_GLYPH_TO;
        glyphs[2] = g_CondorNumber;
        for (i = 0; i < 3; i++) {
            CondorCopyInfoGlyph(glyphs[i], i + 192, 6);
        }
    }
    setRECT(&g_CondorUploadRect, CONDOR_PANELS_VRAM_X + 0x18, 0xC0, 12, 48);
    LoadImage(&g_CondorUploadRect, g_CondorImage);
    DrawSync(0);
    CondorDrawFunds(kind);
}
