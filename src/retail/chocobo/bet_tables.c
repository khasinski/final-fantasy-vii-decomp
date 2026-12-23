#include "chocobo_retail.h"

// The price of no to three tickets in the classes C to S.
s32 g_ChocoboBetCost[4][4] = {
    {0, 100, 200, 300},
    {0, 200, 400, 600},
    {0, 300, 600, 900},
    {0, 500, 1000, 1500},
};

RECT g_ChocoboBetScreen = {0, 0, 320, 480};

s32 g_ChocoboPreviewPitch = 64;
s32 g_ChocoboPreviewYaw = 0;
s32 g_ChocoboPreviewRoll = 128;

POLY_F4 g_ChocoboFadePoly = {5 << 24, 0, 0, 0, 0x2A, 0, 0, 320, 0, 0, 240, 320, 240};

// The screen lines of the first to the last racer.
s32 g_ChocoboResultRows[NUM_CHOCOBO] = {56, 90, 123, 153, 183, 213};

ChocoboBetPair g_ChocoboBetPairs[15] = {
    {0, 1, 0, 0},
    {0, 2, 1, 0},
    {0, 3, 2, 0},
    {0, 4, 3, 0},
    {0, 5, 4, 0},
    {1, 2, 0, 1},
    {1, 3, 1, 1},
    {1, 4, 2, 1},
    {1, 5, 3, 1},
    {2, 3, 4, 1},
    {2, 4, 0, 2},
    {2, 5, 1, 2},
    {3, 4, 2, 2},
    {3, 5, 3, 2},
    {4, 5, 4, 2},
};

SPRT g_ChocoboBetBackground = {4 << 24, 0x80, 0x80, 0x80, 0x64, 0, 0, 0, 0, getClut(320, 492), 256, 231};
SPRT g_ChocoboBetBackgroundRight = {4 << 24, 0x80, 0x80, 0x80, 0x64, 256, 0, 0, 0, getClut(320, 492), 64, 231};

// An empty textured triangle sets the draw page for the following 16x16 sprites.
POLY_FT3 g_ChocoboDigitPage = {7 << 24, 128, 128, 128, 0x24};

s32 g_ChocoboPreviewFrame = 0;

// Each corner has its texture coordinates; the packet starts at the lower left one.
#define PANEL(code, left, bottom, right, top, uLeft, vBottom, uRight, vTop, clut, tpage)                               \
    {9 << 24, 0x80, 0x80, 0x80, code, left, bottom, uLeft, vBottom, clut, left, top, uLeft, vTop, tpage,               \
     right, bottom, uRight, vBottom, 0, right, top, uRight, vTop, 0}

POLY_FT4 g_ChocoboBetPanels[4 * 10] = {
    // Class C
    PANEL(0x2C, 6, 37, 238, 3, 0, 221, 231, 188, getClut(320, 489), 0xB5),
    PANEL(0x2C, 238, 37, 314, 3, 124, 113, 199, 80, getClut(320, 489), 0xB5),
    PANEL(0x2C, 192, 60, 314, 38, 124, 187, 245, 166, getClut(320, 488), 0xB5),
    PANEL(0x2C, 192, 83, 314, 61, 124, 187, 245, 166, getClut(320, 488), 0xB5),
    PANEL(0x2C, 192, 106, 314, 84, 124, 187, 245, 166, getClut(320, 488), 0xB5),
    PANEL(0x2C, 192, 208, 314, 107, 0, 181, 121, 80, getClut(320, 488), 0xB5),
    PANEL(0x2C, 192, 118, 212, 107, 44, 45, 63, 35, getClut(320, 487), 0xB6),
    PANEL(0x2C, 294, 118, 314, 107, 44, 57, 63, 47, getClut(320, 487), 0xB6),
    PANEL(0x2C, 192, 231, 314, 209, 124, 187, 245, 166, getClut(320, 488), 0xB5),
    PANEL(0x2C, 6, 231, 180, 152, 0, 78, 173, 0, getClut(320, 489), 0xB5),
    // Class B
    PANEL(0x2E, 6, 37, 238, 3, 0, 221, 231, 188, getClut(320, 489), 0x95),
    PANEL(0x2E, 238, 37, 314, 3, 124, 113, 199, 80, getClut(320, 489), 0x95),
    PANEL(0x2E, 192, 60, 314, 38, 124, 187, 245, 166, getClut(320, 488), 0x95),
    PANEL(0x2E, 192, 83, 314, 61, 124, 187, 245, 166, getClut(320, 488), 0x95),
    PANEL(0x2E, 192, 106, 314, 84, 124, 187, 245, 166, getClut(320, 488), 0x95),
    PANEL(0x2E, 192, 208, 314, 107, 0, 181, 121, 80, getClut(320, 488), 0x95),
    PANEL(0x2C, 192, 118, 212, 107, 46, 44, 65, 34, getClut(320, 488), 0x96),
    PANEL(0x2C, 294, 118, 314, 107, 46, 57, 65, 47, getClut(320, 488), 0x96),
    PANEL(0x2E, 192, 231, 314, 209, 124, 187, 245, 166, getClut(320, 488), 0x95),
    PANEL(0x2E, 6, 231, 180, 152, 0, 79, 173, 0, getClut(320, 489), 0x95),
    // Class A
    PANEL(0x2E, 6, 37, 238, 3, 0, 209, 231, 178, getClut(320, 489), 0x95),
    PANEL(0x2E, 238, 37, 314, 3, 124, 109, 197, 78, getClut(320, 489), 0x95),
    PANEL(0x2E, 192, 60, 314, 38, 124, 177, 243, 158, getClut(320, 488), 0x95),
    PANEL(0x2E, 192, 83, 314, 61, 124, 177, 243, 158, getClut(320, 488), 0x95),
    PANEL(0x2E, 192, 106, 314, 84, 124, 177, 243, 158, getClut(320, 488), 0x95),
    PANEL(0x2E, 192, 208, 314, 107, 0, 177, 120, 78, getClut(320, 488), 0x95),
    PANEL(0x2C, 192, 118, 212, 107, 44, 45, 64, 35, getClut(320, 488), 0x96),
    PANEL(0x2C, 294, 118, 314, 107, 44, 57, 64, 47, getClut(320, 488), 0x96),
    PANEL(0x2E, 192, 231, 314, 209, 124, 177, 243, 158, getClut(320, 488), 0x95),
    PANEL(0x2E, 6, 231, 180, 152, 0, 77, 171, 0, getClut(320, 489), 0x95),
    // Class S
    PANEL(0x2C, 6, 37, 238, 3, 0, 221, 231, 188, getClut(320, 489), 0xB5),
    PANEL(0x2C, 238, 37, 314, 3, 124, 113, 199, 80, getClut(320, 489), 0xB5),
    PANEL(0x2C, 192, 60, 314, 38, 124, 187, 245, 166, getClut(320, 488), 0xB5),
    PANEL(0x2C, 192, 83, 314, 61, 124, 187, 245, 166, getClut(320, 488), 0xB5),
    PANEL(0x2C, 192, 106, 314, 84, 124, 187, 245, 166, getClut(320, 488), 0xB5),
    PANEL(0x2C, 192, 208, 314, 107, 0, 181, 121, 80, getClut(320, 488), 0xB5),
    PANEL(0x2C, 192, 118, 212, 107, 44, 46, 63, 35, getClut(320, 487), 0xB6),
    PANEL(0x2C, 294, 118, 314, 107, 44, 58, 63, 47, getClut(320, 487), 0xB6),
    PANEL(0x2C, 192, 231, 314, 209, 124, 187, 245, 166, getClut(320, 488), 0xB5),
    PANEL(0x2C, 6, 231, 180, 152, 0, 79, 171, 0, getClut(320, 489), 0xB5),
};

POLY_FT4 g_ChocoboResultPanels[4 * 9] = {
    // Class C
    PANEL(0x2C, 6, 37, 238, 3, 0, 221, 231, 188, getClut(320, 489), 0xB5),
    PANEL(0x2C, 238, 37, 314, 3, 124, 113, 199, 80, getClut(320, 489), 0xB5),
    PANEL(0x2C, 186, 75, 314, 49, 124, 139, 251, 114, getClut(320, 488), 0xB5),
    PANEL(0x2C, 186, 108, 314, 82, 124, 139, 251, 114, getClut(320, 488), 0xB5),
    PANEL(0x2C, 192, 141, 314, 115, 124, 165, 245, 140, getClut(320, 488), 0xB5),
    PANEL(0x2C, 192, 171, 314, 145, 124, 165, 245, 140, getClut(320, 488), 0xB5),
    PANEL(0x2C, 192, 201, 314, 175, 124, 165, 245, 140, getClut(320, 488), 0xB5),
    PANEL(0x2C, 192, 231, 314, 205, 124, 165, 245, 140, getClut(320, 488), 0xB5),
    PANEL(0x2C, 6, 231, 180, 152, 0, 78, 173, 0, getClut(320, 489), 0xB5),
    // Class B
    PANEL(0x2E, 6, 37, 238, 3, 0, 221, 231, 188, getClut(320, 489), 0x95),
    PANEL(0x2E, 238, 37, 314, 3, 124, 113, 199, 80, getClut(320, 489), 0x95),
    PANEL(0x2E, 186, 75, 314, 49, 124, 139, 251, 114, getClut(320, 488), 0x95),
    PANEL(0x2E, 186, 108, 314, 82, 124, 139, 251, 114, getClut(320, 488), 0x95),
    PANEL(0x2E, 192, 141, 314, 115, 124, 165, 245, 140, getClut(320, 488), 0x95),
    PANEL(0x2E, 192, 171, 314, 145, 124, 165, 245, 140, getClut(320, 488), 0x95),
    PANEL(0x2E, 192, 201, 314, 175, 124, 165, 245, 140, getClut(320, 488), 0x95),
    PANEL(0x2E, 192, 231, 314, 205, 124, 165, 245, 140, getClut(320, 488), 0x95),
    PANEL(0x2E, 6, 231, 180, 152, 0, 79, 173, 0, getClut(320, 489), 0x95),
    // Class A
    PANEL(0x2E, 6, 37, 238, 3, 0, 209, 231, 178, getClut(320, 489), 0x95),
    PANEL(0x2E, 238, 37, 314, 3, 124, 109, 197, 78, getClut(320, 489), 0x95),
    PANEL(0x2E, 186, 75, 314, 49, 124, 133, 251, 110, getClut(320, 488), 0x95),
    PANEL(0x2E, 186, 108, 314, 82, 124, 133, 251, 110, getClut(320, 488), 0x95),
    PANEL(0x2E, 192, 141, 314, 115, 124, 157, 243, 134, getClut(320, 488), 0x95),
    PANEL(0x2E, 192, 171, 314, 145, 124, 157, 243, 134, getClut(320, 488), 0x95),
    PANEL(0x2E, 192, 201, 314, 175, 124, 157, 243, 134, getClut(320, 488), 0x95),
    PANEL(0x2E, 192, 231, 314, 205, 124, 157, 243, 134, getClut(320, 488), 0x95),
    PANEL(0x2E, 6, 231, 180, 152, 0, 77, 171, 0, getClut(320, 489), 0x95),
    // Class S
    PANEL(0x2C, 6, 37, 238, 3, 0, 221, 231, 188, getClut(320, 489), 0xB5),
    PANEL(0x2C, 238, 37, 314, 3, 124, 113, 199, 80, getClut(320, 489), 0xB5),
    PANEL(0x2C, 186, 75, 314, 49, 124, 139, 251, 114, getClut(320, 488), 0xB5),
    PANEL(0x2C, 186, 108, 314, 82, 124, 139, 251, 114, getClut(320, 488), 0xB5),
    PANEL(0x2C, 192, 141, 314, 115, 124, 165, 245, 140, getClut(320, 488), 0xB5),
    PANEL(0x2C, 192, 171, 314, 145, 124, 165, 245, 140, getClut(320, 488), 0xB5),
    PANEL(0x2C, 192, 201, 314, 175, 124, 165, 245, 140, getClut(320, 488), 0xB5),
    PANEL(0x2C, 192, 231, 314, 205, 124, 165, 245, 140, getClut(320, 488), 0xB5),
    PANEL(0x2C, 6, 231, 180, 152, 0, 79, 171, 0, getClut(320, 489), 0xB5),
};
