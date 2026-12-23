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

SPRT g_ChocoboBetBackground = {4 << 24, 0x80, 0x80, 0x80, 0x64, 0, 0, 0, 0, 0x7B14, 256, 231};
SPRT g_ChocoboBetBackgroundRight = {4 << 24, 0x80, 0x80, 0x80, 0x64, 256, 0, 0, 0, 0x7B14, 64, 231};
