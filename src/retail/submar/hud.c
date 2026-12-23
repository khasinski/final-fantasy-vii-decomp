//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

#define SUB_COLOR_MARKED 0x64808080 // with the command of a sprite
#define SUB_COLOR_DIM 0x64202020

// Puts the number of the sunk enemies into the text of the end, before the number of all of them.
void SubSetSunkCount(void) {
    int digit;
    int value = g_SubEnemySunk + g_SubEnemySinking;

    digit = value / 10;
    g_SubTextTarget[SUB_TARGET_LAST - 4].u0 = digit * 16;
    digit = value % 10;
    digit *= 16;
    g_SubTextTarget[SUB_TARGET_LAST - 3].u0 = digit;
}

// Lights one of the two answers to the question whether to give up, and darkens the other one.
void SubMarkQuitChoice(int yes) {
    unsigned int yesColor = SUB_COLOR_MARKED;
    unsigned int noColor = SUB_COLOR_DIM;

    if (!yes) {
        yesColor = SUB_COLOR_DIM;
        noColor = SUB_COLOR_MARKED;
    }
    *(u32*)&g_SubTextQuit[SUB_QUIT_LAST - 2].r0 = yesColor;
    *(u32*)&g_SubTextQuit[SUB_QUIT_LAST].r0 = noColor;
}
