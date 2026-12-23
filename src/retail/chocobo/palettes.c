//! PSYQ=4.0 CC1=2.7.2 UNROLL=true FORCE_ADDR=true
//! JP: PSYQ=3.3 CC1=2.7.2 UNROLL=true FORCE_ADDR=true

#include "chocobo_retail.h"

// Loads the palettes of the racer icons: the usual one of each place, or the colour of the player's bird and the black
// one of the special rival.
void ChocoboLoadRacerPalettes(void) {
    RECT rect = {624, 250, 16, NUM_CHOCOBO};
    u32 colors[NUM_CHOCOBO * CHOCOBO_CLUT_WORDS];
    u32* palette;
    u32 i;

    for (i = 0; i < LEN(colors); i++) {
        colors[i] = g_ChocoboDefaultCluts[i];
    }
    if (g_ChocoboPlayerRacing) {
        // Valid colours are 0..4. Yellow and gold use the same CLUT but different markers.
        switch (Savemap.memory_bank_3[CHOCOBO_VAR_COLOR]) {
        case CHOCOBO_GREEN:
            palette = g_ChocoboSpecialCluts[2];
            break;
        case CHOCOBO_BLUE:
            palette = g_ChocoboSpecialCluts[1];
            break;
        case CHOCOBO_BLACK:
            palette = g_ChocoboSpecialCluts[0];
            break;
        case CHOCOBO_YELLOW:
        case CHOCOBO_GOLD:
            palette = g_ChocoboSpecialCluts[3];
            break;
        }
        for (i = 0; i < CHOCOBO_CLUT_WORDS; i++) {
            colors[i] = palette[i];
        }
    }
    if (Savemap.memory_bank_3[CHOCOBO_VAR_SPECIAL_RIVAL]) {
        for (i = CHOCOBO_CLUT_WORDS; i < 2 * CHOCOBO_CLUT_WORDS; i++) {
            colors[i] = g_ChocoboSpecialCluts[0][i - CHOCOBO_CLUT_WORDS];
        }
    }
    LoadImage(&rect, colors);
    if (g_ChocoboPlayerRacing) {
        g_ChocoboIndicatorColors[0] = g_ChocoboPlayerColors[Savemap.memory_bank_3[CHOCOBO_VAR_COLOR]];
    }
    if (Savemap.memory_bank_3[CHOCOBO_VAR_SPECIAL_RIVAL]) {
        g_ChocoboIndicatorColors[1].r = g_ChocoboIndicatorColors[1].g =
            g_ChocoboIndicatorColors[1].b = 128;
    }
}
